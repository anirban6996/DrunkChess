use std::fmt;

use crate::moves::{Move, MoveFlag};
use crate::piece::{Color, Piece, PieceType};

pub const START_FEN: &str = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

/// Squares are indexed 0..64 with 0 = a8 and 63 = h1 (row-major from Black's side).
pub fn square_from_notation(notation: &str) -> Option<usize> {
    let mut chars = notation.chars();
    let file = chars.next()?;
    let rank = chars.next()?;
    if chars.next().is_some() || !('a'..='h').contains(&file) || !('1'..='8').contains(&rank) {
        return None;
    }
    let col = file as usize - 'a' as usize;
    let row = 8 - (rank as usize - '0' as usize);
    Some(row * 8 + col)
}

pub fn square_name(square: usize) -> String {
    let file = (b'a' + (square % 8) as u8) as char;
    let rank = (b'8' - (square / 8) as u8) as char;
    format!("{file}{rank}")
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct CastlingRights {
    pub white_kingside: bool,
    pub white_queenside: bool,
    pub black_kingside: bool,
    pub black_queenside: bool,
}

impl CastlingRights {
    pub const NONE: CastlingRights = CastlingRights {
        white_kingside: false,
        white_queenside: false,
        black_kingside: false,
        black_queenside: false,
    };

    /// Any move from or to one of these squares means the king or rook
    /// involved has moved or been captured, so the matching right is lost.
    fn update_for_square(&mut self, square: usize) {
        match square {
            60 => {
                self.white_kingside = false;
                self.white_queenside = false;
            }
            63 => self.white_kingside = false,
            56 => self.white_queenside = false,
            4 => {
                self.black_kingside = false;
                self.black_queenside = false;
            }
            7 => self.black_kingside = false,
            0 => self.black_queenside = false,
            _ => {}
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Board {
    pub grid: [Option<Piece>; 64],
    pub castling: CastlingRights,
    pub en_passant: Option<usize>,
}

impl Board {
    pub fn starting_position() -> Board {
        Board::from_fen(START_FEN).expect("start FEN is valid").0
    }

    /// Parses the first four FEN fields. Returns the board and the side to move.
    pub fn from_fen(fen: &str) -> Result<(Board, Color), String> {
        let mut fields = fen.split_whitespace();
        let placement = fields.next().ok_or("missing piece placement")?;
        let side = fields.next().unwrap_or("w");
        let castling = fields.next().unwrap_or("-");
        let en_passant = fields.next().unwrap_or("-");

        let mut grid = [None; 64];
        let rows: Vec<&str> = placement.split('/').collect();
        if rows.len() != 8 {
            return Err(format!("expected 8 ranks, got {}", rows.len()));
        }
        for (row, text) in rows.iter().enumerate() {
            let mut col = 0;
            for c in text.chars() {
                if let Some(skip) = c.to_digit(10) {
                    col += skip as usize;
                } else {
                    let piece = Piece::from_symbol(c).ok_or(format!("bad piece '{c}'"))?;
                    if col >= 8 {
                        return Err(format!("rank {} too long", 8 - row));
                    }
                    grid[row * 8 + col] = Some(piece);
                    col += 1;
                }
            }
            if col != 8 {
                return Err(format!("rank {} has {col} squares", 8 - row));
            }
        }

        let side = match side {
            "w" => Color::White,
            "b" => Color::Black,
            other => return Err(format!("bad side to move '{other}'")),
        };

        let mut rights = CastlingRights::NONE;
        for c in castling.chars() {
            match c {
                'K' => rights.white_kingside = true,
                'Q' => rights.white_queenside = true,
                'k' => rights.black_kingside = true,
                'q' => rights.black_queenside = true,
                '-' => {}
                other => return Err(format!("bad castling flag '{other}'")),
            }
        }

        let en_passant = match en_passant {
            "-" => None,
            sq => Some(square_from_notation(sq).ok_or(format!("bad en passant square '{sq}'"))?),
        };

        Ok((
            Board {
                grid,
                castling: rights,
                en_passant,
            },
            side,
        ))
    }

    /// Applies a move without checking legality.
    pub fn make_move(&mut self, m: Move) {
        let actor = self.grid[m.from].expect("make_move: no piece on from-square");

        match m.flag {
            MoveFlag::EnPassant => {
                let victim = match actor.color {
                    Color::White => m.to + 8,
                    Color::Black => m.to - 8,
                };
                self.grid[victim] = None;
            }
            MoveFlag::KingsideCastle => {
                self.grid[m.from + 1] = self.grid[m.from + 3].take();
            }
            MoveFlag::QueensideCastle => {
                self.grid[m.from - 1] = self.grid[m.from - 4].take();
            }
            _ => {}
        }

        let placed = match m.flag {
            MoveFlag::Promotion(kind) => Piece::new(kind, actor.color),
            _ => actor,
        };
        self.grid[m.to] = Some(placed);
        self.grid[m.from] = None;

        self.castling.update_for_square(m.from);
        self.castling.update_for_square(m.to);

        self.en_passant = match m.flag {
            MoveFlag::DoublePawnPush => Some((m.from + m.to) / 2),
            _ => None,
        };
    }

    pub fn king_square(&self, color: Color) -> Option<usize> {
        self.grid
            .iter()
            .position(|&p| p == Some(Piece::new(PieceType::King, color)))
    }
}

impl fmt::Display for Board {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        writeln!(f)?;
        for row in 0..8 {
            write!(f, "{}  ", 8 - row)?;
            for col in 0..8 {
                let c = self.grid[row * 8 + col].map_or('.', Piece::symbol);
                write!(f, "{c} ")?;
            }
            writeln!(f)?;
        }
        writeln!(f, "\n   a b c d e f g h")
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn notation_round_trips() {
        assert_eq!(square_from_notation("a8"), Some(0));
        assert_eq!(square_from_notation("h1"), Some(63));
        assert_eq!(square_from_notation("e2"), Some(52));
        assert_eq!(square_from_notation("i1"), None);
        for sq in 0..64 {
            assert_eq!(square_from_notation(&square_name(sq)), Some(sq));
        }
    }
}
