//----------------------------------------------------------------------------
// Copyright 2019, Ed Keenan, all rights reserved.
//----------------------------------------------------------------------------

#include <stdio.h>
#include <assert.h>

#include "Framework.h"
#include "STMazeSolverDFS.h"
#include "STMazeSolverBFS.h"
#include "MTMazeStudentSolver.h"

#define INPUT_NAME_SIZE 64
#define UNUSED_VAR(x) ((void)x)

// change to "1" for the final submission
#define FINAL_SUBMIT 1


int main(int argc, char *argv[]) 
{
	UNUSED_VAR(argc);
	UNUSED_VAR(argv);


#if !FINAL_SUBMIT
	char inFileName[INPUT_NAME_SIZE] = "Maze10kx10k_D.data";
#else
	char inFileName[INPUT_NAME_SIZE];
	memset(inFileName,0x0,INPUT_NAME_SIZE);
	strcpy_s( inFileName, INPUT_NAME_SIZE, argv[1]);
#endif

	Trace::out("Maze: start(%s) ------------\n",inFileName);

	// Create timers 
	PerformanceTimer ST_DFS_Timer;
	PerformanceTimer ST_BFS_Timer;
	PerformanceTimer MT_Student_Timer;
	 
	// Create a maze
	Maze *pMaze;

	// -- STMazeSolverBFS -----------------------------------------------------------
	Trace::out("\n Maze: STMazeSolverBFS\n");

	// Create and load Maze - Data is atomic_int
		pMaze = new Maze();
		pMaze->Load(inFileName);

		// Solve it
		ST_BFS_Timer.Tic(); 

			STMazeSolverBFS stSolverBFS(pMaze);
			std::vector<Direction> *pSolutionBFS = stSolverBFS.Solve();
		
		ST_BFS_Timer.Toc();

		// Verify solution - do not delete, it is not timed
		pMaze->checkSolution( *pSolutionBFS );

		// release memory
		delete pSolutionBFS;
		delete pMaze;

	// -- STMazeSolverDFS -----------------------------------------------------------
	Trace::out("\n Maze: STMazeSolverDFS\n");

		// Create and load Maze - Data is atomic_int
		pMaze = new Maze();
		pMaze->Load(inFileName);

		// Solve it
		ST_DFS_Timer.Tic(); 

			STMazeSolverDFS stSolverDFS(pMaze);
			std::vector<Direction> *pSolutionDFS = stSolverDFS.Solve();
		
		ST_DFS_Timer.Toc();

		// Verify solution - do not delete, it is not timed
		pMaze->checkSolution( *pSolutionDFS );

		// release memory
		delete pSolutionDFS;
		delete pMaze;

	// -- Multi-Threaded Student Solver ----------------------------------------------
	Trace::out("\n Maze: MTStudentSolver\n");

		// Create and load Maze - Data is atomic_int
		pMaze = new Maze();
		pMaze->Load(inFileName);

		// Solve it
		MT_Student_Timer.Tic(); 

			MTMazeStudentSolver mtStudentSolver(pMaze);
			std::vector<Direction> *pSolutionStudent = mtStudentSolver.Solve();
		
		MT_Student_Timer.Toc();

		// Verify solution - do not delete, it is not timed
		pMaze->checkSolution( *pSolutionStudent );

		// release memory
		delete pSolutionStudent;
		delete pMaze;
		 
	// Stats --------------------------------------------------------------------------

		float ST_DFSTime = ST_DFS_Timer.TimeInSeconds();
		float ST_BFSTime = ST_BFS_Timer.TimeInSeconds();
		float MT_StudentTime = MT_Student_Timer.TimeInSeconds();

		Trace::out("\n");
		Trace::out("Results (%s):\n\n",inFileName);
		Trace::out("   BFS      : %f s\n",ST_BFSTime);
		Trace::out("   DFS      : %f s\n",ST_DFSTime);
		Trace::out("   Student  : %f s\n",MT_StudentTime);

	Trace::out("\nMaze: end() --------------\n\n"); 

}

//--- End of File ------------------------------

