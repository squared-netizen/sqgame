// The generic state machine, tested with a context that has nothing to do with gridworld.
import stateMachine;
import terminal;
import std;
#include "check.h"

using namespace sq;

struct App
{
    std::string log;
    int count{0};
    int items{0}; // how many menu commands the List screen shows
};

using M = state::Machine<App>;
using S = state::State<App>;

struct Child : S
{
    std::string title() const override { return "Child"; }
    void onEnter(M &m) override { m.ctx().log += "[enter child]"; }
    void onExit(M &m) override { m.ctx().log += "[exit child]"; }
    void build(M &) override
    {
        add("close me", [](M &m) { m.pop(); });
        add("close and say", [](M &m) {
            m.say("closed");
            m.pop();
        });
    }
};

struct Other : S
{
    std::string title() const override { return "Other"; }
};

struct Home : S
{
    std::string title() const override { return "Home"; }
    void build(M &m) override
    {
        add("count", [](M &m) { ++m.ctx().count; });
        add("child", [](M &m) { m.push<Child>(); });
        add("swap", [](M &m) { m.replace<Other>(); });
        add(std::format("dynamic {}", m.ctx().count), [](M &) {});
        add("quit", [](M &m) { m.quit(); });
    }
};

struct List : S
{
    std::string title() const override { return "List"; }
    void build(M &m) override
    {
        for (int i = 0; i < m.ctx().items; ++i)
            add(std::format("item {}", i + 1), [i](M &m) { m.ctx().log += std::format("<{}>", i + 1); });
    }
};

static void numberingAndSelf()
{
    App app;
    M m(app);
    m.silent(true);
    m.push<Home>();
    CHECK(m.depth() == 1);
    m.step("1");
    m.step(" 1 \n"); // whitespace is ignored
    CHECK(app.count == 2);
    CHECK(m.current()->commands().size() == 5);
    CHECK(m.current()->commands()[3].label == "dynamic 2"); // rebuilt after every command
}

static void pushPopReplaceQuit()
{
    App app;
    M m(app);
    m.silent(true);
    m.push<Home>();
    m.step("2"); // push Child
    CHECK(m.depth() == 2 && m.current()->title() == "Child");
    CHECK(m.path() == "Home > Child");
    m.step("1"); // the command pops its own state
    CHECK(m.depth() == 1 && m.current()->title() == "Home");
    CHECK(app.log == "[enter child][exit child]");

    m.step("2");
    m.step("2");
    CHECK(m.message() == "closed"); // say() before pop() survives the move
    m.step("2");
    m.step("0"); // built-in back
    CHECK(m.depth() == 1);

    m.step("3"); // replace Home with Other
    CHECK(m.depth() == 1 && m.current()->title() == "Other");
    CHECK(!m.finished());
    m.step("0"); // back from the only state quits
    CHECK(m.finished());

    App app2;
    M m2(app2);
    m2.silent(true);
    m2.push<Home>();
    m2.step("5");
    CHECK(m2.finished());
    App app3;
    M m3(app3);
    m3.silent(true);
    m3.push<Home>();
    m3.step("q");
    CHECK(m3.finished());
}

static void badInput()
{
    App app;
    M m(app);
    m.silent(true);
    m.push<Home>();
    for (const char *bad : {"", "x", "0x", "99", "-1", "1.5", "2 3"})
    {
        m.step(bad);
        CHECK(m.message().contains("is not a choice"));
        CHECK(m.depth() == 1 && app.count == 0);
    }
}

static void paging()
{
    App app;
    app.items = 25;
    M m(app);
    m.silent(true);
    m.push<List>();
    CHECK(m.pageCount() == 3 && m.page() == 0);
    m.step("n");
    m.step("n");
    CHECK(m.page() == 2);
    m.step("n");
    CHECK(m.message().contains("last page") && m.page() == 2);
    m.step("19"); // numbers are absolute, not per page
    CHECK(app.log == "<19>");
    m.step("p");
    CHECK(m.page() == 1);
    m.step("p");
    m.step("p");
    CHECK(m.message().contains("first page"));

    m.setPageSize(5);
    CHECK(m.pageCount() == 5);

    // The menu shrinking pulls the page back in range.
    m.step("n");
    m.step("n");
    app.items = 3;
    m.step("1");
    CHECK(m.page() == 0 && m.pageCount() == 1);
}

static void drawing()
{
    App app;
    M m(app);
    std::ostringstream os;
    terminal::setOutput(os);
    m.push<Home>();
    m.push<Child>();
    m.draw();
    terminal::resetOutput();
    const std::string s = os.str();
    CHECK(s.starts_with("\033[2J\033[H")); // clears the screen first
    CHECK(s.contains("Home > Child"));
    CHECK(s.contains("  1)") && s.contains(" close me")); // the number is colored, the label is not
    CHECK(s.contains("0) Back"));
}

static void runReadsInput()
{
    App app;
    M m(app);
    std::ostringstream os;
    terminal::setOutput(os);
    std::istringstream in("1\n1\nq\n");
    terminal::setInput(in);
    m.push<Home>();
    m.run();
    terminal::resetInput();
    terminal::resetOutput();
    CHECK(app.count == 2 && m.finished());
}

// A screen that is played with single keys instead of a numbered menu.
struct Pad : S
{
    std::string title() const override { return "Pad"; }
    bool keys() const override { return true; }
    std::string keyHelp() const override { return "a add   x exit"; }
    bool onKey(M &m, int key) override
    {
        if (key == 'a')
        {
            ++m.ctx().count;
            m.say("added");
            return true;
        }
        if (key == terminal::Key::Up)
        {
            m.ctx().count += 10;
            return true;
        }
        if (key == 'x')
        {
            m.pop();
            return true;
        }
        return false;
    }
};

struct HomeToPad : Home
{
    void build(M &m) override
    {
        Home::build(m);
        add("pad", [](M &m) { m.push<Pad>(); });
    }
};

static void keyScreens()
{
    App app;
    M m(app);
    m.silent(true);
    m.push<HomeToPad>();
    m.key('a'); // not a key screen: ignored
    CHECK(app.count == 0);
    m.step("6");
    CHECK(m.current()->title() == "Pad");
    m.key('a');
    CHECK(app.count == 1 && m.message() == "added");
    m.key(terminal::Key::Up);
    CHECK(app.count == 11);
    m.key('z'); // unused: nothing happens
    CHECK(m.depth() == 2);
    m.key('q'); // unused q goes back
    CHECK(m.depth() == 1);
    m.step("6");
    m.key(terminal::Key::Escape);
    CHECK(m.depth() == 1);
    m.step("6");
    m.key('x'); // the screen's own pop
    CHECK(m.depth() == 1);
    m.step("6");
    m.key(terminal::Key::CtrlC);
    CHECK(m.finished());
}

static void keyScreenDrawsHelp()
{
    App app;
    M m(app);
    std::ostringstream os;
    terminal::setOutput(os);
    m.push<Pad>();
    m.draw();
    terminal::resetOutput();
    const std::string s = os.str();
    CHECK(s.starts_with("\033[2J\033[H"));
    CHECK(s.contains("a add   x exit"));
    CHECK(!s.contains("0) "));
}

static void runReadsKeys()
{
    App app;
    M m(app);
    std::ostringstream os;
    terminal::setOutput(os);
    std::istringstream in("aa\033[Aq");
    terminal::setInput(in);
    m.push<Pad>();
    m.run();
    terminal::resetInput();
    terminal::resetOutput();
    CHECK(app.count == 12); // a, a, up arrow (+10); q goes back out of the only screen
    CHECK(m.finished());
}

static void decodingKeys()
{
    auto read = [](const std::string &bytes) {
        std::istringstream in(bytes);
        terminal::setInput(in);
        std::vector<int> keys;
        for (;;)
        {
            const int k = terminal::readKey();
            if (k == terminal::Key::Eof)
                break;
            keys.push_back(k);
        }
        terminal::resetInput();
        return keys;
    };
    CHECK((read("hj<") == std::vector<int>{'h', 'j', '<'}));
    CHECK((read("\033[A\033[B\033[C\033[D") ==
           std::vector<int>{terminal::Key::Up, terminal::Key::Down, terminal::Key::Right, terminal::Key::Left}));
    CHECK((read("\033OA") == std::vector<int>{terminal::Key::Up})); // application mode arrows
    CHECK((read("\033") == std::vector<int>{terminal::Key::Escape}));
    CHECK((read("\r\n") == std::vector<int>{terminal::Key::Enter, terminal::Key::Enter}));
    CHECK((read("\033[Zq") == std::vector<int>{terminal::Key::Escape, 'q'})); // unknown sequence: Escape, then the rest
}

int main()
{
    numberingAndSelf();
    pushPopReplaceQuit();
    badInput();
    paging();
    drawing();
    runReadsInput();
    keyScreens();
    keyScreenDrawsHelp();
    runReadsKeys();
    decodingKeys();
    return finish("statemachine_test");
}
