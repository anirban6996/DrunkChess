mod board;
mod engine;
mod moves;
mod piece;
mod rng;
mod uci;

use std::io::{self, BufRead, Cursor, Read, Write};

use board::Board;
use piece::Color;
use rng::Rng;

fn main() -> io::Result<()> {
    let rng = Rng::from_time();
    let stdin = io::stdin();
    let mut input = stdin.lock();

    match std::env::args().nth(1).as_deref() {
        Some("uci") => return uci::run(input, io::stdout().lock(), rng),
        Some("demo") => return demo(&mut input, rng),
        Some(other) => {
            eprintln!("unknown mode '{other}' (expected 'uci' or 'demo')");
            std::process::exit(2);
        }
        None => {}
    }

    // No mode given: GUIs always open with "uci", so let the first line decide.
    println!("DrunkChess: press ENTER for a demo match, or send 'uci'.");
    let mut first = String::new();
    if input.read_line(&mut first)? == 0 {
        return Ok(());
    }
    if first.trim() == "uci" {
        // Replay the "uci" line we consumed, then continue with the rest of stdin.
        let rest = Cursor::new(first).chain(input);
        uci::run(rest, io::stdout().lock(), rng)
    } else {
        demo(&mut input, rng)
    }
}

/// The original automated match: random moves for both sides, one per ENTER.
fn demo(input: &mut impl BufRead, mut rng: Rng) -> io::Result<()> {
    let mut board = Board::starting_position();
    let mut turn = Color::White;
    let mut move_count = 1;
    let mut line = String::new();

    println!("Starting an automated example match...");

    loop {
        println!("--- Move {move_count} ({}) ---", turn.name());
        print!("{board}");

        let moves = engine::legal_moves(&board, turn);
        if moves.is_empty() {
            if engine::in_check(&board, turn) {
                println!("CHECKMATE! {} wins!", turn.opposite().name());
            } else {
                println!("STALEMATE! It's a draw.");
            }
            return Ok(());
        }

        let chosen = moves[rng.below(moves.len())];
        println!("{} plays {chosen}\n", turn.name());
        board.make_move(chosen);

        turn = turn.opposite();
        if turn == Color::White {
            move_count += 1;
        }

        print!("Press ENTER to play the next move...");
        io::stdout().flush()?;
        line.clear();
        if input.read_line(&mut line)? == 0 {
            println!();
            return Ok(()); // stdin closed
        }
    }
}
