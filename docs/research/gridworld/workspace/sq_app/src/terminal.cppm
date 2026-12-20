module;

#include <poll.h>
#include <termios.h>
#include <unistd.h>

export module terminal;

import std;

export namespace sq::terminal
{
    // Everything printed by the terminal, view and stateMachine modules goes through out().
    // It is std::cout unless you point it elsewhere (setOutput), which is how tests read a screen.
    inline std::ostream *&outputSlot()
    {
        static std::ostream *slot = &std::cout;
        return slot;
    }

    inline std::ostream &out()
    {
        return *outputSlot();
    }

    inline void setOutput(std::ostream &os)
    {
        outputSlot() = &os;
    }

    inline void resetOutput()
    {
        outputSlot() = &std::cout;
    }

    // Where input comes from: std::cin unless pointed elsewhere (tests give it a string).
    // Menu screens read lines from in(); single-key screens read keys with readKey().
    inline std::istream *&inputSlot()
    {
        static std::istream *slot = &std::cin;
        return slot;
    }

    inline std::istream &in()
    {
        return *inputSlot();
    }

    inline void setInput(std::istream &is)
    {
        inputSlot() = &is;
    }

    inline void resetInput()
    {
        inputSlot() = &std::cin;
    }

    // ANSI foreground colors (the number is the escape code).
    enum class Color
    {
        Default = 39,
        Red = 31,
        Green = 32,
        Yellow = 33,
        Blue = 34,
        Magenta = 35,
        Cyan = 36,
        White = 37,
        Gray = 90,
    };

    inline void setColor(Color c)
    {
        std::print(out(), "\033[{}m", static_cast<int>(c));
    }

    inline void bold()
    {
        std::print(out(), "\033[1m");
    }

    // Swap foreground and background: used to show a cursor. resetColor() ends it.
    inline void reverse()
    {
        std::print(out(), "\033[7m");
    }

    inline void clear()
    {
        std::print(out(), "\033[2J\033[H");
    }

    inline void clearLine()
    {
        std::print(out(), "\033[2K\r");
    }

    inline void resetColor()
    {
        std::print(out(), "\033[0m");
    }

    inline void hideCursor()
    {
        std::print(out(), "\033[?25l");
    }

    inline void showCursor()
    {
        std::print(out(), "\033[?25h");
    }

    // Make what has been printed visible now (needed before waiting for input after a prompt).
    inline void flush()
    {
        out().flush();
    }

    // Show a message and wait for Enter. Returns at once if input has ended.
    inline void pause(std::string_view message = "Press Enter to continue")
    {
        std::print(out(), "\n{}", message);
        flush();
        std::string ignored;
        std::getline(in(), ignored);
    }

    // ------------------------------------------------------------------- keys
    //
    // readKey() waits for ONE key press (no Enter needed) and returns its code:
    // a plain character is its own code ('h', '<', ' '); the rest are the Key values.
    // Arrow keys come back as Key::Up/Down/Left/Right. When input is not a terminal
    // (a pipe, or after setInput in a test) it reads characters from in() instead, with the same decoding.
    enum Key : int
    {
        Eof = -1,
        CtrlC = 3,
        CtrlD = 4,
        Enter = 10, // Enter and Return both
        Escape = 27,
        Up = 1000,
        Down,
        Right,
        Left,
    };

    namespace detail
    {
        inline bool isTerminal()
        {
            return inputSlot() == &std::cin && ::isatty(STDIN_FILENO) != 0; // a redirected input is never a keyboard
        }

        // Puts the terminal in "one key at a time, no echo" mode for as long as it lives.
        class RawMode
        {
            termios m_saved{};
            bool m_on{false};

          public:
            RawMode()
            {
                if (!isTerminal() || ::tcgetattr(STDIN_FILENO, &m_saved) != 0)
                    return;
                termios raw = m_saved;
                raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO | ISIG)); // ISIG off: Ctrl-C arrives as a key
                raw.c_cc[VMIN] = 1;
                raw.c_cc[VTIME] = 0;
                m_on = ::tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0;
            }
            ~RawMode()
            {
                if (m_on)
                    ::tcsetattr(STDIN_FILENO, TCSANOW, &m_saved);
            }
            RawMode(const RawMode &) = delete;
            RawMode &operator=(const RawMode &) = delete;
        };

        inline int nextByte()
        {
            if (isTerminal())
            {
                unsigned char c = 0;
                return ::read(STDIN_FILENO, &c, 1) == 1 ? c : Key::Eof;
            }
            const int c = in().get();
            return c == std::char_traits<char>::eof() ? static_cast<int>(Key::Eof) : c;
        }

        // Is another byte already waiting (the rest of an arrow-key sequence)?
        inline bool byteWaiting()
        {
            if (isTerminal())
            {
                pollfd p{STDIN_FILENO, POLLIN, 0};
                return ::poll(&p, 1, 25) > 0;
            }
            return in().rdbuf()->in_avail() > 0;
        }
    }

    inline int readKey()
    {
        detail::RawMode raw;
        int c = detail::nextByte();
        if (c == '\r')
            return Key::Enter;
        if (c != Key::Escape)
            return c;
        // Escape on its own, or the start of an arrow key: ESC [ A / B / C / D (or ESC O A...)
        if (!detail::byteWaiting())
            return Key::Escape;
        const int second = detail::nextByte();
        if ((second != '[' && second != 'O') || !detail::byteWaiting())
            return Key::Escape;
        switch (detail::nextByte())
        {
        case 'A': return Key::Up;
        case 'B': return Key::Down;
        case 'C': return Key::Right;
        case 'D': return Key::Left;
        default: return Key::Escape;
        }
    }
}
