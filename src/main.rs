mod board;
mod engine;
mod moves;
mod piece;

use std::io::{self, BufRead, Write};
use std::time::{SystemTime, UNIX_EPOCH};

use board::Board;
use piece::Color;

/// Small xorshift64* generator so the engine needs no external crates.
struct Rng(u64);

impl Rng {
    fn from_time() -> Rng {
        let nanos = SystemTime::now()
            .duration_since(UNIX_EPOCH)
            .map(|d| d.as_nanos() as u64)
            .unwrap_or(0x9E37_79B9_7F4A_7C15);
        Rng(nanos | 1)
    }

    fn next_u64(&mut self) -> u64 {
        self.0 ^= self.0 >> 12;
        self.0 ^= self.0 << 25;
        self.0 ^= self.0 >> 27;
        self.0.wrapping_mul(0x2545_F491_4F6C_DD1D)
    }

    fn below(&mut self, n: usize) -> usize {
        (self.next_u64() % n as u64) as usize
    }
}

fn main() {
    let mut rng = Rng::from_time();
    let mut board = Board::starting_position();
    let mut turn = Color::White;
    let mut move_count = 1;

    let stdin = io::stdin();
    let mut input = stdin.lock();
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
            break;
        }

        let chosen = moves[rng.below(moves.len())];
        println!("{} plays {chosen}\n", turn.name());
        board.make_move(chosen);

        turn = turn.opposite();
        if turn == Color::White {
            move_count += 1;
        }

        print!("Press ENTER to play the next move...");
        io::stdout().flush().ok();
        line.clear();
        if input.read_line(&mut line).unwrap_or(0) == 0 {
            println!();
            break; // stdin closed
        }
    }
}
