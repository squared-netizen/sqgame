// A small, generic menu state machine for terminal screens. It knows nothing about gridworld.
//
//   Machine<Ctx>   a stack of states plus the loop that draws and reads input.
//   State<Ctx>     subclass it for each screen. Override:
//                    title()    the screen's name
//                    show(m)    print this screen's information (the screen is already cleared)
//                    build(m)   fill the menu with add("label", lambda); called before every draw
//                    onEnter / onExit   optional hooks
//   Ctx            your own struct: whatever the screens share (the world, settings...).
//                  Reach it from any state or command with m.ctx().
//
// A menu is a vector of commands. The number the user types is the command's position in it
// (1 = first). Each command is a lambda that does something and, if it likes, asks the machine to
// move: m.push<NextScreen>(args...), m.pop(), m.replace<Screen>(args...), m.quit(), and can leave a
// one-line note for the next draw with m.say("...").
//
// Moves requested inside a command take effect after the command returns, so a command can safely
// pop the very state it belongs to.
//
// Built-in keys: 0 or b = back (quit from the first screen), q = quit, n / p = next / previous
// page when the menu is longer than one page. The screen is cleared and redrawn after every input.
//
// Menus are for navigating: screens, settings, choices. A screen that is played rather than read
// (a map you walk around, a cursor you move) can ask for single key presses instead of lines:
// override keys() to return true and onKey(m, key) to act on each key (terminal::Key codes; plain
// characters are their own code). It has no numbered menu. If onKey does not use a key, q and Escape
// go back and Ctrl-C quits. keyHelp() is one line shown under the screen.
//
//     struct App { int fed = 0; };
//     struct Home : state::State<App>
//     {
//         std::string title() const override { return "Home"; }
//         void build(state::Machine<App>& m) override
//         {
//             add("Feed the cat", [](auto& m) { ++m.ctx().fed; m.say("Purr."); });
//             add("Settings",     [](auto& m) { m.template push<Settings>(); });
//         }
//     };
//     App app;  state::Machine<App> machine(app);  machine.push<Home>();  machine.run();
export module stateMachine;

import std;
import terminal;

export namespace sq::state
{
    template <class Ctx> class Machine;

    template <class Ctx> struct Command
    {
        std::string label;
        std::function<void(Machine<Ctx> &)> run;
    };

    template <class Ctx> class State
    {
        friend class Machine<Ctx>;
        std::vector<Command<Ctx>> m_commands;

      protected:
        // Call from build(). The command's position in the list is the number the user types.
        void add(std::string label, std::function<void(Machine<Ctx> &)> run)
        {
            m_commands.push_back({std::move(label), std::move(run)});
        }

      public:
        virtual ~State() = default;

        virtual std::string title() const = 0;
        virtual void show(Machine<Ctx> &) {}  // print the information for this screen
        virtual void build(Machine<Ctx> &) {} // add() this screen's commands; runs before every draw
        virtual void onEnter(Machine<Ctx> &) {}
        virtual void onExit(Machine<Ctx> &) {}

        // Single-key screens (see the top of this file).
        virtual bool keys() const { return false; }
        virtual std::string keyHelp() const { return {}; }
        virtual bool onKey(Machine<Ctx> &, int /*key*/) { return false; } // true: the key was used

        const std::vector<Command<Ctx>> &commands() const { return m_commands; }
    };

    template <class Ctx> class Machine
    {
        struct Frame
        {
            std::unique_ptr<State<Ctx>> state;
            std::size_t page{0};
        };
        enum class OpKind
        {
            Push,
            Pop,
            Replace
        };
        struct Op
        {
            OpKind kind;
            std::unique_ptr<State<Ctx>> state;
        };

        Ctx &m_ctx;
        std::vector<Frame> m_stack;
        std::vector<Op> m_pending;
        std::string m_message;
        std::size_t m_pageSize{9};
        bool m_busy{false}; // true while a command or hook runs: moves are queued, not applied
        bool m_quit{false};
        bool m_silent{false};

        static std::string_view trim(std::string_view s)
        {
            while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r'))
                s.remove_prefix(1);
            while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n'))
                s.remove_suffix(1);
            return s;
        }

        std::size_t pageCountFor(std::size_t commands) const
        {
            return commands == 0 ? 1 : (commands + m_pageSize - 1) / m_pageSize;
        }

        void queue(OpKind kind, std::unique_ptr<State<Ctx>> state)
        {
            m_pending.push_back({kind, std::move(state)});
            if (!m_busy)
                settle();
        }

        void enter(std::unique_ptr<State<Ctx>> state)
        {
            m_stack.push_back({std::move(state), 0});
            m_stack.back().state->onEnter(*this);
        }

        void leave()
        {
            m_stack.back().state->onExit(*this);
            m_stack.pop_back();
            if (m_stack.empty())
                m_quit = true;
        }

        void applyPending()
        {
            while (!m_pending.empty())
            {
                Op op = std::move(m_pending.front());
                m_pending.erase(m_pending.begin());
                switch (op.kind)
                {
                case OpKind::Push:
                    enter(std::move(op.state));
                    break;
                case OpKind::Pop:
                    if (!m_stack.empty())
                        leave();
                    break;
                case OpKind::Replace:
                    if (!m_stack.empty())
                    {
                        m_stack.back().state->onExit(*this);
                        m_stack.pop_back(); // not leave(): replacing the only state is not quitting
                    }
                    enter(std::move(op.state));
                    break;
                }
            }
        }

        void rebuildTop()
        {
            if (m_stack.empty())
                return;
            Frame &f = m_stack.back();
            f.state->m_commands.clear();
            f.state->build(*this);
            f.page = std::min(f.page, pageCountFor(f.state->m_commands.size()) - 1);
        }

        // Applies queued moves and leaves the top state's menu freshly built.
        void settle()
        {
            m_busy = true;
            for (;;)
            {
                applyPending();
                rebuildTop(); // build() may itself ask to move
                if (m_pending.empty())
                    break;
            }
            m_busy = false;
        }

      public:
        explicit Machine(Ctx &ctx) : m_ctx(ctx) {}

        Ctx &ctx() { return m_ctx; }

        // --- moving between states (queued while a command runs) -------------------

        template <class S, class... Args> void push(Args &&...args)
        {
            queue(OpKind::Push, std::make_unique<S>(std::forward<Args>(args)...));
        }
        void push(std::unique_ptr<State<Ctx>> state) { queue(OpKind::Push, std::move(state)); }

        template <class S, class... Args> void replace(Args &&...args)
        {
            queue(OpKind::Replace, std::make_unique<S>(std::forward<Args>(args)...));
        }
        void replace(std::unique_ptr<State<Ctx>> state) { queue(OpKind::Replace, std::move(state)); }

        // Go back one state. Popping the last state ends the machine.
        void pop() { queue(OpKind::Pop, nullptr); }

        void quit() { m_quit = true; }

        // A line shown under the next draw (cleared by the next input).
        void say(std::string text) { m_message = std::move(text); }

        // --- running ------------------------------------------------------

        // Handle one line of input: a command number, or one of the built-in keys.
        void step(std::string_view raw)
        {
            m_message.clear();
            if (m_stack.empty())
            {
                m_quit = true;
                return;
            }
            const std::string_view in = trim(raw);
            Frame &f = m_stack.back();
            const std::size_t count = f.state->m_commands.size();

            if (in == "q" || in == "Q")
            {
                m_quit = true;
            }
            else if (in == "0" || in == "b" || in == "B")
            {
                pop();
            }
            else if (in == "n" || in == "N")
            {
                if (f.page + 1 < pageCountFor(count))
                    ++f.page;
                else
                    m_message = "That is the last page.";
            }
            else if (in == "p" || in == "P")
            {
                if (f.page > 0)
                    --f.page;
                else
                    m_message = "That is the first page.";
            }
            else
            {
                std::size_t n = 0;
                const auto [end, ec] = std::from_chars(in.data(), in.data() + in.size(), n);
                if (in.empty() || ec != std::errc{} || end != in.data() + in.size() || n < 1 || n > count)
                {
                    m_message = std::format("'{}' is not a choice here.", in);
                }
                else
                {
                    m_busy = true;
                    // The command lives in this state's vector; moves are queued, so the state
                    // outlives the call even if the command pops it.
                    f.state->m_commands[n - 1].run(*this);
                    m_busy = false;
                    settle();
                }
            }
        }

        // Clear the screen and draw the current state: path, title, its information, its menu.
        void draw()
        {
            if (m_silent || m_stack.empty())
                return;
            std::ostream &out = terminal::out();
            Frame &f = m_stack.back();
            const auto &cmds = f.state->m_commands;

            terminal::clear();
            terminal::setColor(terminal::Color::Gray);
            std::println(out, "{}", path());
            terminal::resetColor();
            terminal::bold();
            std::println(out, "{}", f.state->title());
            terminal::resetColor();
            std::println(out, "");

            f.state->show(*this);

            std::println(out, "");
            if (f.state->keys())
            {
                terminal::setColor(terminal::Color::Cyan);
                std::println(out, "{}", f.state->keyHelp());
                terminal::resetColor();
                if (!m_message.empty())
                {
                    terminal::setColor(terminal::Color::Yellow);
                    std::println(out, "\n{}", m_message);
                    terminal::resetColor();
                }
                terminal::flush();
                return;
            }
            const std::size_t pages = pageCountFor(cmds.size());
            const std::size_t first = f.page * m_pageSize;
            const std::size_t last = std::min(cmds.size(), first + m_pageSize);
            for (std::size_t i = first; i < last; ++i)
            {
                terminal::setColor(terminal::Color::Cyan);
                std::print(out, "{:>3})", i + 1);
                terminal::resetColor();
                std::println(out, " {}", cmds[i].label);
            }
            if (pages > 1)
                std::println(out, "      page {}/{}   n) next   p) previous", f.page + 1, pages);
            std::println(out, "  0) {}   q) quit", m_stack.size() > 1 ? "Back" : "Quit");

            if (!m_message.empty())
            {
                terminal::setColor(terminal::Color::Yellow);
                std::println(out, "\n{}", m_message);
                terminal::resetColor();
            }
            std::print(out, "\n> ");
            terminal::flush();
        }

        // Handle one key press on a single-key screen (a screen whose keys() is true).
        // On any other screen the key is ignored.
        void key(int code)
        {
            m_message.clear();
            if (m_stack.empty())
            {
                m_quit = true;
                return;
            }
            if (code == terminal::Key::CtrlC || code == terminal::Key::CtrlD || code == terminal::Key::Eof)
            {
                m_quit = true;
                return;
            }
            State<Ctx> &s = *m_stack.back().state;
            if (!s.keys())
                return;
            m_busy = true;
            const bool used = s.onKey(*this, code);
            m_busy = false;
            if (!used && (code == 'q' || code == 'Q' || code == terminal::Key::Escape))
                pop();
            settle();
        }

        // Draw, read input, act on it, repeat until the user quits or input ends.
        // Menu screens read a line; single-key screens read one key press.
        void run()
        {
            while (!finished())
            {
                draw();
                if (current() && current()->keys())
                {
                    const int code = terminal::readKey();
                    if (code == terminal::Key::Eof)
                        break;
                    key(code);
                    continue;
                }
                std::string line;
                if (!std::getline(terminal::in(), line))
                    break;
                step(line);
            }
            terminal::resetColor();
        }

        // --- inspecting (for tests and tools) -------------------------------

        bool finished() const { return m_quit || m_stack.empty(); }
        std::size_t depth() const { return m_stack.size(); }
        State<Ctx> *current() { return m_stack.empty() ? nullptr : m_stack.back().state.get(); }
        const std::string &message() const { return m_message; }
        std::size_t page() const { return m_stack.empty() ? 0 : m_stack.back().page; }
        std::size_t pageCount() const
        {
            return m_stack.empty() ? 1 : pageCountFor(m_stack.back().state->m_commands.size());
        }

        std::string path() const
        {
            std::string p;
            for (const Frame &f : m_stack)
                p += (p.empty() ? "" : " > ") + f.state->title();
            return p;
        }

        void setPageSize(std::size_t n) { m_pageSize = n == 0 ? 1 : n; }
        void silent(bool on) { m_silent = on; } // true: draw() prints nothing
    };
}
