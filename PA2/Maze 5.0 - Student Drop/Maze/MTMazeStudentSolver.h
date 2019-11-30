//----------------------------------------------------------------------------
// Copyright 2019, Ed Keenan, all rights reserved.
//----------------------------------------------------------------------------

#ifndef MT_Maze_Student_Solver_H
#define MT_Maze_Student_Solver_H

#include <assert.h>
#include <list>
#include <vector>

#include "Maze.h"
#include "MazeSolver.h"
#include "Direction.h"

#include "SkippingMazeSolver.h"


#include <thread>

// Feel free to change your class any way you see fit
// It needs to inherit at some point from the MazeSolver
class MTMazeStudentSolver : public MazeSolver 
{
public: 
	MTMazeStudentSolver(Maze *maze) 
	: MazeSolver( maze )
	{
		assert(pMaze);
	}

	std::vector<Choice> helperSolve(Position& currentPos, bool& top, std::atomic_bool& quit)
	{
		// Initializing the data structure (vector) inside the function of where it is being actually
		// utilized is far more performant than passing a reference (maybe even pointer???)
		// to that data structure...

		std::vector<Choice> pChoiceStack;
		pChoiceStack.reserve(VECTOR_RESERVE_SIZE);  // Optimized allocations...

		Choice ch;

		pChoiceStack.push_back(firstChoice(currentPos, top, quit));

		while (quit.load(std::memory_order_seq_cst) == false and !(pChoiceStack.size() == 0))
		{
			ch = pChoiceStack.back();

			if (quit.load(std::memory_order_seq_cst) == false and ch.isDeadend())
			{
				// backtrack.
				pChoiceStack.pop_back();

				// Do NOT need to UNSET the bits at a DEADEND!!!

				/* std::atomic_fetch_and(&this->pMaze->pMazeData[ch.at.row *
					this->pMaze->width + ch.at.col], 0x03); */

				if (!(pChoiceStack.size() == 0))
				{
					pChoiceStack.back().pChoices.pop_front();
				}

				continue;
			}

			if (quit.load(std::memory_order_seq_cst) == false)
			{
				// Follow ALWAYS returns a NEW FRONTEIR or a DEADEND...
				pChoiceStack.push_back(follow(ch.at, ch.pChoices.front(), top, quit));
			}
		}

		return pChoiceStack;
	}

	Choice follow(Position at, Direction dir, bool& top, std::atomic_bool& quit)
	{
		ListDirection Choices;
		Direction go_to = dir;

		Direction came_from = reverseDir(dir);

		// If we are the coming from the top thread, we want to set bit pattern to where we are GOING...
		// BEFORE we actually move to that new Cell/Position
		// So set the bit here PRIOR to the move...
		if (top == true) { setBit(std::ref(at), std::ref(go_to)); }

		at = at.move(go_to);

		do
		{
			// For any decent sized maze...the sequence of the checks becomes far more important!!!
			// It is very rare on a large maze that you will have 1 of the threads get to the start/end
			// (basically doing all the work by itself...).

			// top thread reaches a cell marked/seen first by the bottom thread...
			if (top == true and
				((this->pMaze->pMazeData[at.row * this->pMaze->width + at.col] & 0xF0)
					!= 0))
			{
				// Set atomic boolean, to notify bottom thread to quit...
				quit.store(true, std::memory_order_seq_cst);
			}

			// bottom thread reaches a cell marked/seen first by the top thread...
			else if (top == false and
				((this->pMaze->pMazeData[at.row * this->pMaze->width + at.col] & 0xF0)
					!= 0))
			{
				// Set atomic boolean, to notify top thread to quit...
				quit.store(true, std::memory_order_seq_cst);
			}

			// top thread reaches end cell...
			else if (top == true and (at == (this->pMaze->getEnd())))
			{
				// Set atomic boolean, to notify bottom thread to quit...
				quit.store(true, std::memory_order_seq_cst);
			}

			// bottom thread reaches start cell...
			else if (top == false and (at == (this->pMaze->getStart())))
			{
				// Set atomic boolean, to notify top thread to quit...
				quit.store(true, std::memory_order_seq_cst);
			}

			// Check boolean
			if (quit.load(std::memory_order_seq_cst) == false)
			{
				Choices = pMaze->getMoves(at);
				Choices.remove(came_from);

				if (Choices.size() == 1)
				{
					go_to = Choices.begin();
					at = at.move(go_to);

					// We do NOT need to set bits, since we only have 1 direction here!!!

					came_from = reverseDir(go_to);
				}
			}

		} while (quit.load(std::memory_order_seq_cst) == false and Choices.size() == 1);

		// If we are coming from the bottom thread, we want to set the bit pattern to where we CAME FROM...
		// Note that pRet is a new frontier...and we only update came_from on frontiers/junctions...
		if (top == false) { setBit(std::ref(at), std::ref(came_from)); }

		// New frontier...
		Choice pRet(at, came_from, Choices);

		return pRet;
	}


	Choice firstChoice(Position pos, bool& top, std::atomic_bool& quit)
	{
		ListDirection Moves = pMaze->getMoves(pos);

		if (Moves.size() == 1)
		{
			Direction tmp = Moves.begin();
			return follow(pos, tmp, std::ref(top), std::ref(quit));
		}
		else
		{
			Choice p(pos, Direction::Uninitialized, Moves);
			return p;
		}
	}

	void setBit(Position& at, Direction& dir)
	{
		// Recall we are only setting bits on junctions
		// (following single path)... maybe figure out how to not set bits on deadends...
		std::atomic_fetch_and(&this->pMaze->pMazeData[at.row *
			this->pMaze->width + at.col], 0x03);

		// Set the north bit...
		if (dir == Direction::North)
		{
			std::atomic_fetch_or(&this->pMaze->pMazeData[at.row *
				this->pMaze->width + at.col], 0x10);
		}

		// Set the south bit...
		else if (dir == Direction::South)
		{
			std::atomic_fetch_or(&this->pMaze->pMazeData[at.row *
				this->pMaze->width + at.col], 0x20);
		}

		// Set the west bit...
		else if (dir == Direction::West)
		{
			std::atomic_fetch_or(&this->pMaze->pMazeData[at.row *
				this->pMaze->width + at.col], 0x40);
		}

		// Set the east bit...
		else if (dir == Direction::East)
		{
			std::atomic_fetch_or(&this->pMaze->pMazeData[at.row *
				this->pMaze->width + at.col], 0x80);
		}
	}

	std::vector<Direction>* Solve() override
	{
		// Do your magic here
		Position startPos = this->pMaze->getStart();
		Position endPos = this->pMaze->getEnd();

		std::atomic_bool quit (false);

		// Needed those just for Pass by Reference I guess...
		bool top = true;
		bool bottom = false;

		std::thread tTop(&MTMazeStudentSolver::helperSolve,
			std::ref(*this), std::ref(startPos),
			std::ref(top), std::ref(quit));

		std::thread tBottom(&MTMazeStudentSolver::helperSolve, 
			std::ref(*this), std::ref(endPos),
			std::ref(bottom), std::ref(quit));

		tTop.join();
		tBottom.join();

		// Build the path...
		std::vector<Direction>* pTopThreadPath = new std::vector<Direction>();
		pTopThreadPath->reserve(VECTOR_RESERVE_SIZE);  // Optimized allocations...

		// Get full solution path.
		Position curr = startPos;
		Direction go_to = Direction::Uninitialized;
		Direction came_from = Direction::Uninitialized;

		while (!(curr == endPos))
		{
			ListDirection pMoves = pMaze->getMoves(curr);

			if (Direction::Uninitialized != came_from)
			{
				pMoves.remove(came_from);
			}

			if (pMoves.size() == 1)
			{
				go_to = pMoves.front();
			}

			// Frontier...
			else if (pMoves.size() > 1)
			{
				// Move in the direction of the set bit...
				if ((this->pMaze->pMazeData[curr.row * this->pMaze->width + curr.col] & 0x80) != 0)
				{
					go_to = Direction::East;
				}

				// Move in the direction of the set bit...
				else if ((this->pMaze->pMazeData[curr.row * this->pMaze->width + curr.col] & 0x40) != 0)
				{
					go_to = Direction::West;
				}

				// Move in the direction of the set bit...
				else if ((this->pMaze->pMazeData[curr.row * this->pMaze->width + curr.col] & 0x20) != 0)
				{
					go_to = Direction::South;
				}

				// Move in the direction of the set bit...
				else if ((this->pMaze->pMazeData[curr.row * this->pMaze->width + curr.col] & 0x10) != 0)
				{
					go_to = Direction::North;
				}
			}

			else if (pMoves.size() == 0)
			{
				printf("Error in solution--leads to deadend.");
				assert(false);
			}

			pTopThreadPath->push_back(go_to);
			curr = curr.move(go_to);
			came_from = reverseDir(go_to);
		}

		return pTopThreadPath;
	}
};

#endif

//--- End of File ------------------------------
