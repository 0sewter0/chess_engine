# ♟️ SRZEngine

**SRZEngine** is a chess engine built from scratch, focused on efficient move generation, game-tree search, and positional evaluation.

The engine combines a **Negamax search with Alpha-Beta pruning**, efficient **bitboard-based move generation**, **Magic Bitboards** for sliding pieces, and a positional evaluation based on **PeSTO Piece-Square Tables** and material balance.

SRZEngine also implements several standard chess-engine techniques, including **transposition tables, Zobrist hashing, move ordering, killer moves, and the UCI protocol**.

---

## ✨ Features

* 🔎 **Negamax** search
* ✂️ **Alpha-Beta pruning**
* 🗂️ **Transposition Table (TT)**
* #️⃣ **Zobrist Hashing**
* 🎯 **Move Ordering**
* 💥 **Killer Moves**
* 🪄 **Magic Bitboards** for sliding piece move generation
* 📊 **PeSTO Piece-Square Tables**
* ♟️ **Material Balance** evaluation
* ⚔️ Separate **Middlegame / Endgame** evaluation
* 🧪 **Perft testing**
* ♜ **UCI protocol** support
* ⚡ Bitboard-based board representation
* ♚ Tested in games against **Stockfish**

---

## 🧠 Search

SRZEngine uses **Negamax** as its main search algorithm.

Negamax provides a compact implementation of the Minimax algorithm by exploiting the zero-sum nature of chess: the evaluation of a position from one player's perspective is the negation of the evaluation from the opponent's perspective.

The search is enhanced with **Alpha-Beta pruning**, significantly reducing the number of positions that need to be evaluated.

```text
                    Root Position
                         │
                  Move Generation
                         │
                         ▼
                     Move Order
                         │
                         ▼
                    Negamax Search
                         │
                ┌────────┴────────┐
                │                 │
          Alpha-Beta           Transposition
            Pruning                Table
                │                 │
                └────────┬────────┘
                         ▼
                     Evaluation
                         │
                         ▼
                     Best Move
```

---

## ⚡ Search Optimizations

### Transposition Table

SRZEngine uses a **Transposition Table** to store previously evaluated positions.

This prevents the engine from repeatedly searching identical positions reached through different move orders.

The TT works together with **Zobrist Hashing**, which provides a compact hash key for each board position.

### Zobrist Hashing

Each position is represented by a Zobrist hash generated from:

* piece placement;
* side to move;
* castling rights;
* en passant state.

The resulting hash is used as the key for the Transposition Table.

### Move Ordering

Good move ordering is essential for Alpha-Beta pruning.

SRZEngine orders moves to search the most promising candidates first, increasing the probability of obtaining strong alpha/beta cutoffs early in the search.

### Killer Moves

The engine also uses **Killer Moves** as part of its move-ordering strategy.

Moves that previously caused a beta cutoff at the same search depth are prioritized when searching other nodes at that depth.

---

## 🪄 Move Generation

SRZEngine uses a **bitboard-based board representation**.

Sliding pieces — **bishops, rooks, and queens** — use **Magic Bitboards** for efficient attack generation.

Magic Bitboards allow the engine to map an occupancy configuration to a precomputed attack set using a magic multiplication and lookup table.

```text
Board Occupancy
       │
       ▼
  Magic Number
       │
       ▼
  Hash / Index
       │
       ▼
Attack Lookup Table
       │
       ▼
 Generated Attacks
```

This provides fast sliding-piece move generation and is particularly useful for reducing the cost of move generation during deep searches.

---

## 📊 Evaluation

The evaluation function combines material and positional information.

### Material Balance

The engine evaluates the material difference between the two sides using piece values.

```text
Material Score =
    White Material - Black Material
```

Material evaluation provides the foundation of the position evaluation.

### PeSTO Piece-Square Tables

SRZEngine uses **PeSTO Piece-Square Tables** to evaluate piece placement.

Piece-Square Tables assign different positional values to pieces depending on their location on the board.

This allows the engine to distinguish between otherwise materially identical positions based on factors such as:

* piece activity;
* centralization;
* king safety;
* pawn structure;
* piece placement.

### Middlegame / Endgame

The evaluation function distinguishes between two major game phases:

```text
             Position
                 │
          ┌──────┴──────┐
          │             │
     Middlegame       Endgame
          │             │
          ▼             ▼
   MG Evaluation   EG Evaluation
```

Separate middlegame and endgame values allow the evaluation function to adapt as the position becomes simpler and the strategic priorities change.

---

## 🧪 Perft Testing

Move generation has been tested using **Perft**.

SRZEngine successfully passed Perft testing at **depth 7**.

```text
Perft Test
    │
    ├── Depth 1
    ├── Depth 2
    ├── ...
    └── Depth 7 ✓
```

*** average speed 16 MNPS ***

Perft testing is used to validate the correctness of legal move generation and helps detect issues involving:

* captures;
* promotions;
* castling;
* en passant;
* checks;
* pinned pieces;
* discovered attacks;
* other legality constraints.

---

## ♜ UCI Protocol

SRZEngine supports the **Universal Chess Interface (UCI)** protocol.

This allows the engine to communicate with compatible chess GUIs and other chess software.

Typical UCI commands include:

```text
uci
isready
position
go
stop
quit
```

This makes SRZEngine usable outside of a custom testing environment and allows it to be connected to standard chess interfaces.

---

## ♚ Testing Against Stockfish

SRZEngine has also been tested in games against **Stockfish**.

During testing, SRZEngine was able to reach **endgame positions against Stockfish**, demonstrating that the engine can maintain a search and evaluation process throughout the different stages of a game.

These games are primarily used as practical tests of the engine's search, evaluation, and overall stability.

> Playing against Stockfish is used as a practical benchmark and development test. It should not be interpreted as a claim that SRZEngine currently matches Stockfish's playing strength.

---

## 🏗️ Engine Architecture

At a high level, the engine can be represented as:

```text
┌─────────────────────────────────────────┐
│                SRZEngine                │
├─────────────────────────────────────────┤
│                                         │
│              UCI Interface              │
│                    │                    │
│                    ▼                    │
│              Search Manager             │
│                    │                    │
│                    ▼                    │
│         Negamax + Alpha-Beta            │
│                    │                    │
│        ┌───────────┼───────────┐        │
│        ▼           ▼           ▼        │
│       TT      Move Ordering   Killer    │
│        │           │          Moves     │
│        │           │                    │
│        └───────────┼────────────────────┤
│                    ▼                    │
│              Move Generator             │
│                    │                    │
│              Bitboards + Magic           │
│                 Bitboards               │
│                    │                    │
│                    ▼                    │
│               Evaluation                │
│                    │                    │
│          ┌─────────┴─────────┐          │
│          ▼                   ▼          │
│      Middlegame           Endgame       │
│          │                   │          │
│          └─────────┬─────────┘          │
│                    ▼                    │
│             Material + PeSTO            │
│                                         │
└─────────────────────────────────────────┘
```

---

## 📋 Technical Overview

| Component               | Implementation       |
| ----------------------- | -------------------- |
| Board Representation    | Bitboards            |
| Search Algorithm        | Negamax              |
| Pruning                 | Alpha-Beta           |
| Transposition Table     | ✓                    |
| Position Hashing        | Zobrist Hashing      |
| Move Ordering           | ✓                    |
| Killer Moves            | ✓                    |
| Sliding Move Generation | Magic Bitboards      |
| Evaluation              | Material + PeSTO     |
| Game Phases             | Middlegame / Endgame |
| Move Generation Testing | Perft                |
| Perft Depth             | 7                    |
| Protocol                | UCI                  |
| External Testing        | Stockfish            |

---

## 🚧 Future Development

Possible areas for further development include:

* [ ] Quiescence Search
* [ ] Iterative Deepening improvements
* [ ] Null Move Pruning
* [ ] Late Move Reductions (LMR)
* [ ] Aspiration Windows
* [ ] History Heuristic
* [ ] SEE (Static Exchange Evaluation)
* [ ] Improved endgame evaluation
* [ ] Syzygy tablebase support
* [ ] Large-scale self-play testing
* [ ] Elo estimation through automated engine tournaments

---

## 🎯 Project Goals

SRZEngine is primarily a project focused on implementing and understanding the core techniques behind modern chess engines.

The project focuses on:

* efficient board representation;
* fast legal move generation;
* efficient game-tree search;
* search optimization techniques;
* positional evaluation;
* correctness through Perft testing;
* practical engine testing against established chess engines.

---

## 📜 License

This project is currently **[unlicensed / specify license]**.

---

## 👤 Author

**SRZEngine** — a chess engine developed from scratch.
