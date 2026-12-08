# DrunkChess

A chess engine that has had a few too many: it knows every rule of chess and
plays a uniformly random legal move every time.

It's written in Rust with no dependencies, and it speaks
[UCI](https://www.chessprogramming.org/UCI), so you can play it from any chess GUI.

## Build

```sh
cargo build --release
```

The binary is `target/release/drunk-chess`.

## Run

| Command | What it does |
| --- | --- |
| `drunk-chess demo` | Watch the engine play itself, one move per ENTER |
| `drunk-chess uci` | Start in UCI mode (for GUIs and scripts) |
| `drunk-chess` | Waits for input: send `uci` for UCI mode, or press ENTER for the demo |

### Playing it in a GUI

Add `target/release/drunk-chess` as a UCI engine in
[Cute Chess](https://cutechess.com/), [Arena](http://www.playwitharena.de/),
[En Croissant](https://encroissant.org/) or any other UCI GUI. No arguments are
needed, because GUIs always open with `uci`.

### UCI commands

| Command | Notes |
| --- | --- |
| `uci`, `isready`, `ucinewgame`, `quit` | Standard handshake |
| `position startpos [moves ...]` | Moves use long algebraic notation, e.g. `e2e4`, `e7e8q` |
| `position fen <fen> [moves ...]` | Illegal moves are reported as `info string error: ...` |
| `go [anything]` | Replies at once with a random legal move; time controls are ignored. `bestmove 0000` means checkmate or stalemate |
| `go perft <n>` | Counts legal move sequences to depth `n`, listed per first move |
| `d` | Prints the board and whose turn it is |

Example session:

```text
$ drunk-chess uci
isready
readyok
position startpos moves e2e4 e7e5
go wtime 60000 btime 60000
info depth 1 score cp 0 pv g1f3
bestmove g1f3
```

## How it works

- `src/board.rs`: 64-square board (`0` = a8, `63` = h1), FEN loading, making moves, castling rights
- `src/engine.rs`: move generation, attack detection, legality filtering, perft
- `src/uci.rs`: the UCI protocol loop
- `src/main.rs`: mode selection and the demo match

Move generation produces every pseudo-legal move, plays each on a copy of the
board, and drops any that leave its own king in check. The engine then picks one
of the remaining moves at random.

## Tests

```sh
cargo test --release
```

The tests check move generation against published
[perft results](https://www.chessprogramming.org/Perft_Results) for the starting
position, Kiwipete and positions 3–5. Between them, those positions cover
castling, en passant, promotions, pins and checks. Other tests cover the UCI
protocol.

## Limitations

- It doesn't search or evaluate positions, by design.
- It doesn't detect the 50-move rule, threefold repetition or insufficient
  material. GUIs normally declare those draws themselves, but the demo can run
  forever (for example, king against king).

## License

[GPL-3.0-or-later](LICENSE)
