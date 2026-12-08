//! Universal Chess Interface front end, so GUIs (Cute Chess, Arena, lichess-bot,
//! etc.) can play against the engine. The engine still picks a random legal move.

use std::io::{BufRead, Write};

use crate::board::{Board, START_FEN};
use crate::engine;
use crate::moves::Move;
use crate::piece::Color;
use crate::rng::Rng;

const ENGINE_NAME: &str = concat!("DrunkChess ", env!("CARGO_PKG_VERSION"));
const ENGINE_AUTHOR: &str = "Anirban Bose";

struct Position {
    board: Board,
    side: Color,
}

impl Position {
    fn start() -> Position {
        let (board, side) = Board::from_fen(START_FEN).expect("start FEN is valid");
        Position { board, side }
    }

    /// Finds the legal move whose UCI text (e.g. `e2e4`, `a7a8q`) matches `text`.
    fn parse_move(&self, text: &str) -> Option<Move> {
        engine::legal_moves(&self.board, self.side)
            .into_iter()
            .find(|m| m.to_string() == text)
    }

    fn play(&mut self, m: Move) {
        self.board.make_move(m);
        self.side = self.side.opposite();
    }
}

/// Runs the UCI loop until `quit` or end of input.
pub fn run(input: impl BufRead, mut out: impl Write, mut rng: Rng) -> std::io::Result<()> {
    let mut pos = Position::start();

    for line in input.lines() {
        let line = line?;
        let mut tokens = line.split_whitespace();
        let Some(command) = tokens.next() else {
            continue;
        };
        let args: Vec<&str> = tokens.collect();

        match command {
            "uci" => {
                writeln!(out, "id name {ENGINE_NAME}")?;
                writeln!(out, "id author {ENGINE_AUTHOR}")?;
                writeln!(out, "uciok")?;
            }
            "isready" => writeln!(out, "readyok")?,
            "ucinewgame" => pos = Position::start(),
            "position" => match parse_position(&args) {
                Ok(p) => pos = p,
                Err(e) => writeln!(out, "info string error: {e}")?,
            },
            "go" => go(&pos, &args, &mut out, &mut rng)?,
            // Search is instant, so there is never anything to stop.
            "stop" | "ponderhit" | "setoption" | "debug" | "register" => {}
            "d" => {
                write!(out, "{}", pos.board)?;
                writeln!(out, "side to move: {}", pos.side.name())?;
            }
            "quit" => break,
            other => writeln!(out, "info string unknown command: {other}")?,
        }
        out.flush()?;
    }
    Ok(())
}

/// `position [startpos | fen <fen>] [moves <m1> <m2> ...]`
fn parse_position(args: &[&str]) -> Result<Position, String> {
    let moves_at = args.iter().position(|&t| t == "moves");
    let (setup, moves) = match moves_at {
        Some(i) => (&args[..i], &args[i + 1..]),
        None => (args, &[][..]),
    };

    let mut pos = match setup.split_first() {
        Some((&"startpos", _)) => Position::start(),
        Some((&"fen", fen)) => {
            let (board, side) = Board::from_fen(&fen.join(" "))?;
            Position { board, side }
        }
        _ => return Err("expected 'startpos' or 'fen'".into()),
    };

    for text in moves {
        let m = pos
            .parse_move(text)
            .ok_or_else(|| format!("illegal move '{text}'"))?;
        pos.play(m);
    }
    Ok(pos)
}

/// Handles `go`. Time controls and depth limits are accepted and ignored,
/// because the engine doesn't search. `go perft <n>` counts moves instead.
fn go(pos: &Position, args: &[&str], out: &mut impl Write, rng: &mut Rng) -> std::io::Result<()> {
    if let ["perft", depth, ..] = args {
        let Ok(depth) = depth.parse::<u32>() else {
            return writeln!(out, "info string error: bad perft depth '{depth}'");
        };
        return perft_divide(pos, depth, out);
    }

    let moves = engine::legal_moves(&pos.board, pos.side);
    if moves.is_empty() {
        // Checkmate or stalemate: UCI's "null move".
        return writeln!(out, "bestmove 0000");
    }
    let chosen = moves[rng.below(moves.len())];
    writeln!(out, "info depth 1 score cp 0 pv {chosen}")?;
    writeln!(out, "bestmove {chosen}")
}

/// Prints the node count under each root move, then the total (Stockfish style).
fn perft_divide(pos: &Position, depth: u32, out: &mut impl Write) -> std::io::Result<()> {
    if depth == 0 {
        return writeln!(out, "\nNodes searched: 1");
    }
    let mut total = 0;
    for m in engine::legal_moves(&pos.board, pos.side) {
        let mut next = pos.board.clone();
        next.make_move(m);
        let n = engine::perft(&next, pos.side.opposite(), depth - 1);
        writeln!(out, "{m}: {n}")?;
        total += n;
    }
    writeln!(out, "\nNodes searched: {total}")
}

#[cfg(test)]
mod tests {
    use super::*;

    fn session(script: &str) -> String {
        let mut out = Vec::new();
        run(script.as_bytes(), &mut out, Rng::seeded(42)).unwrap();
        String::from_utf8(out).unwrap()
    }

    #[test]
    fn handshake() {
        let out = session("uci\nisready\nquit\n");
        assert!(out.starts_with("id name DrunkChess"));
        assert!(out.contains("uciok\n"));
        assert!(out.ends_with("readyok\n"));
    }

    #[test]
    fn bestmove_is_legal() {
        let out = session("position startpos moves e2e4 e7e5\ngo wtime 1000 btime 1000\n");
        let best = out
            .lines()
            .last()
            .unwrap()
            .strip_prefix("bestmove ")
            .unwrap();
        let pos = parse_position(&["startpos", "moves", "e2e4", "e7e5"]).unwrap();
        assert_eq!(pos.side, Color::White);
        assert!(pos.parse_move(best).is_some(), "{best} is not legal");
    }

    #[test]
    fn checkmated_side_returns_null_move() {
        // Fool's mate: White is checkmated.
        let out = session("position startpos moves f2f3 e7e5 g2g4 d8h4\ngo\n");
        assert_eq!(out, "bestmove 0000\n");
    }

    #[test]
    fn fen_with_promotion_moves() {
        let pos = parse_position(&[
            "fen",
            "8/P7/8/8/8/8/8/k6K",
            "w",
            "-",
            "-",
            "0",
            "1",
            "moves",
            "a7a8n",
        ])
        .unwrap();
        assert_eq!(pos.board.grid[0].unwrap().symbol(), 'N');
        assert_eq!(pos.side, Color::Black);
    }

    #[test]
    fn illegal_move_is_rejected() {
        assert!(parse_position(&["startpos", "moves", "e2e5"]).is_err());
        let out = session("position startpos moves e2e5\n");
        assert!(out.starts_with("info string error"));
    }

    #[test]
    fn perft_command() {
        let out = session("position startpos\ngo perft 3\n");
        assert!(out.ends_with("Nodes searched: 8902\n"));
        assert_eq!(out.lines().filter(|l| l.contains(": ")).count(), 21);
    }
}
