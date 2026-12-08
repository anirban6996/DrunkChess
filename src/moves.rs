use std::fmt;

use crate::board::square_name;
use crate::piece::PieceType;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum MoveFlag {
    /// A normal move to an empty square.
    Quiet,
    /// Taking an enemy piece.
    Capture,
    /// A pawn moving two squares from its starting rank.
    DoublePawnPush,
    /// The sneaky pawn capture.
    EnPassant,
    /// O-O
    KingsideCastle,
    /// O-O-O
    QueensideCastle,
    /// Pawn reaches the last rank and becomes the given piece.
    Promotion(PieceType),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Move {
    pub from: usize,
    pub to: usize,
    pub flag: MoveFlag,
}

impl Move {
    pub const fn new(from: usize, to: usize, flag: MoveFlag) -> Move {
        Move { from, to, flag }
    }
}

/// Long algebraic (UCI-style) notation, e.g. `e2e4`, `e7e8q`.
impl fmt::Display for Move {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "{}{}", square_name(self.from), square_name(self.to))?;
        if let MoveFlag::Promotion(kind) = self.flag {
            let c = match kind {
                PieceType::Queen => 'q',
                PieceType::Rook => 'r',
                PieceType::Bishop => 'b',
                PieceType::Knight => 'n',
                _ => '?',
            };
            write!(f, "{c}")?;
        }
        Ok(())
    }
}
