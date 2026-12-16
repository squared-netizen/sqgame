// package.sqgame: The game engine from Cataclysm: DDA
//
// The package's surface, a C++ module: a workspace made with the package
// imports it (`import sqgame;`). More modules beside it are its
// own; name them sqgame.something, or make them partitions.

export module sqgame;

export namespace sqgame {

/// Replace with the package's own.
[[nodiscard]] constexpr const char* name() noexcept {
    return "package.sqgame";
}

}  // namespace sqgame
