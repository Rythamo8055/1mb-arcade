# Multiplayer Wave — Rules and Sources

This wave was checked against published rule sets before the kits were changed.
Research used the **Agent Reach web channel** for search and page reading, plus
the linked primary pages. The collection now has **100 games**; the broken Ludo
prototype was removed instead of being shipped.

## Source list

| Game | Source used |
|---|---|
| Tic Tac Toe | [Wikipedia: Tic-tac-toe](https://en.wikipedia.org/wiki/Tic-tac-toe) |
| Memory Match | [Bicycle: Concentration](https://bicyclecards.com/how-to-play/concentration/), [Wikipedia: Concentration](https://en.wikipedia.org/wiki/Concentration_(card_game)) |
| Dots & Boxes | [Wikipedia: Dots and boxes](https://en.wikipedia.org/wiki/Dots_and_boxes), [UT tournament rules PDF](https://web.ma.utexas.edu/users/smmg/archive/2008/gameboard.pdf) |
| Snakes & Ladders | [Wikipedia: Snakes and ladders](https://en.wikipedia.org/wiki/Snakes_and_ladders), [kawu rules variant](https://kawu.com/snakes-and-ladders/rules) |
| Mancala (Kalah) | [Wikipedia: Kalah](https://en.wikipedia.org/wiki/Kalah) |
| Go Fish | [Pagat: Go Fish](https://www.pagat.com/quartet/gofish.html) |
| Old Maid | [Bicycle: Old Maid](https://bicyclecards.com/how-to-play/old-maid) |
| Dominoes | [Pagat: Block Dominoes](https://www.pagat.com/domino/line/block.html), [Print & Play: Dominoes](https://printandplaygame.com/rules/dominoes/) |
| Nine Men's Morris | [Nine Men's Morris manual](https://www.nine-mens-morris.net/manual.html), [Wikipedia: Nine men's morris](https://en.wikipedia.org/wiki/Nine_men%27s_morris) |
| Ludo (removed) | [Wikipedia: Ludo](https://en.wikipedia.org/wiki/Ludo), [Traditional Games Federation of India](https://www.traditionalgamesindia.com/games-list/ludo/) |

## Implemented rules

### Tic Tac Toe

- 3×3 grid, X moves first.
- Three marks in a row, column or diagonal win; a full board without a line is
  a draw.
- 1P uses a CPU that takes an immediate win, blocks an immediate loss, then
  prefers centre, corners and the first free square.

### Memory Match (Concentration)

- 4×4 layout, eight ranks in two suits (16 cards).
- Two cards are flipped per turn. A rank match removes the pair, scores it and
  keeps the turn; a miss flips both cards back and passes the turn.
- The player with the most pairs wins; a tied score is a draw.

### Dots & Boxes

- 6×6 dot grid, 25 boxes.
- A turn draws one horizontal or vertical edge between adjacent dots.
- Completing the fourth side of a box claims it and grants one extra turn.
  Closing two boxes in one move still grants only one extra turn.
- All 25 boxes end the game; the higher score wins.

### Snakes & Ladders

- 10×10 boustrophedon board, one die, tokens start off the board.
- A six grants another roll. Ladders and snakes resolve immediately.
- An exact roll is required to land on 100; an overshoot leaves the token in
  place. First to 100 wins.
- The six-again and exact-roll rules are a published variant
  ([kawu](https://kawu.com/snakes-and-ladders/rules)); the board's six snakes
  and six ladders are original.

### Mancala (Kalah)

- Six pits and one store per player; four seeds in every pit. Player 1's store
  is on the right, Player 2's on the left.
- Sowing moves counter-clockwise, includes the player's own store and skips the
  opponent's store.
- A last seed in the player's store grants another turn. A last seed in an empty
  own pit captures that seed plus the opposite pit.
- When one side is empty, the player who still has seeds takes all remaining
  seeds on their side into their store. The larger store wins; a tie is a draw.

### Go Fish

- 52-card deck, seven cards each for two players.
- A player asks for a rank they already hold. The opponent gives every card of
  that rank; the asker continues.
- If the opponent has none, the asker draws one card. Drawing the asked rank
  grants another turn; otherwise the turn passes.
- Four of a rank is a book and is removed immediately.
- The game ends when the stock is empty or a hand is empty. Most books wins; a
  tie is a draw.

### Old Maid

- 51 cards: one queen removed, leaving one unpaired queen.
- All initial pairs are discarded; three of a kind leaves one card.
- On a turn, the player draws one card blindly from the opponent's hand and
  discards any pair it forms.
- In the two-player game the first player to empty their hand wins; the other
  player is left holding the odd queen.

### Dominoes (Block)

- Double-six set. Seven tiles each; the other 14 tiles are set aside and are not
  drawn.
- The highest double leads and is played automatically; if neither player has a
  double, the highest total tile leads.
- Tiles match either open end. Doubles are placed across the line but are not
  spinners.
- A player who cannot match either end passes. The round ends when a player
  plays their last tile or both players are blocked.
- The player who goes out wins; in a blocked round the lower pip count wins, and
  equal pips are a draw. Scoring is one round per game.

### Nine Men's Morris

- Nine pieces each; placement, then movement along the lines.
- Three in a line is a mill and removes one opponent piece.
- A piece in an opponent's mill may not be removed while the opponent has a
  piece outside a mill. When a mill is formed, legal removal targets pulse with
  a butter outline and the side panel says `P1 MILL` / `TAKE SKY`; clicking a
  protected piece shows `PROTECTED`. Forming a mill is not itself a win — you
  must take a sky piece first.
- A player with exactly three pieces may fly to any empty point.
- A player loses when reduced to two pieces or, with more than three pieces,
  has no legal move. The optional repetition/draw rule is not implemented;
  multiple mills remove one piece per move.

## Removed: Ludo

The previous Ludo used a 36-cell perimeter track and four-cell home lanes. That
is not a standard Ludo board: a standard board has a 52-square shared track, a
six-square home column per colour, blockades, safe squares and the three-six
rule. It was removed rather than shipped as a misleading adaptation. A
faithful rebuild can be added later against the Ludo sources above.

## 2P presentation

All nine games support 1P vs CPU and local 2P via `T` in the menu. The card and
tile games reveal only the hand of the player whose turn it is. Ludo is no
longer in the menu.
