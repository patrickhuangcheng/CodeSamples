// RollDice.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
/* Implement a game of dice
We expect this question to take approximately 60-90 minutes.
You are being asked to design and implement a simple game of dice with two players—a human player and a computer-controlled player.
The rules are as follows:
•	The game is divided into “rounds.”  During each round, each player gets one “turn.”
•	On a turn the player rolls two six-sided dice.
•	The player wins the round that gets a double (or higher double if both get doubles). If neither player gets a double then the higher total wins.  If they both have the same total, then the player with the highest number on a die win.  If they both rolled the same numbers on their dice, then the round is a draw and neither player gets a point.
•	On the next round the two players switch turns, i.e. the second one to roll becomes the first one to roll and vice versa.
•	The rounds continue until the human player decides to quit.
Now, before you go off and implement this game realize there is one catch, the computer player must have a winning average close to 70% but this game of “cheater’s dice” should still appear “almost” random and thus fair to the human player every time it’s played. So, while the game may not follow the above list of rules exactly, it should appear to the player that it does.  Provide a short description and then implement the game.  You need to explain how the computer cheats and why it still appears fair. Comment your code to explain all functionality. Important Note: Concentrate on core functionality. Do not worry about a user interface or other secondary or unrequested features.

*/

/* The solution is as below:
	In order to appear "almost" random, it's not a good idea to constrain or affect results of rolling dice. Instead, swapping the winner when possible.
	There are three results of one turn: the computer player wins, the human player wins and turn draw (same total). Turn draw is skipped as it does not affect the win/lose rate.
	In order to ensure the computer player to have a winning average close to 70%, it should control the human player winning probability as 30%. As per the Pseudo Random Distribution look-up table, the C value should be 0.11895 with the nominal chance as 30% for the event (human wins) occurs within 9 turns, regardless of draw turns.
*/
#include <iostream>
#include <stdlib.h> /* srand, rand */
#include <time.h>   /* time */
#include <conio.h>  /* getch */
#include <string>

/* true random number generation */
static int RollDie(int DieSize = 6)
{
	return ((int)(std::rand() % DieSize) + 1);
}

/* Determining if the event occurs with Pseudo Random Distribution */
static bool ShouldThePlayerAWin(bool IsWinExternally = false)
{
	// scale 100000 times
	static const int DieSize = 100000;
	// 	static const int CValue = 11895; should be this, but the pratical is 3222 whose nominal chance as 15%
	static const int CValue = 3222;

	static int CurCValue = CValue;
	if (IsWinExternally)
	{
		CurCValue = CValue;
		return true;
	}
	else if (RollDie(DieSize) <= CurCValue)
	{
		CurCValue = CValue;
		return true;
	}
	else
	{
		CurCValue += CurCValue;
		return false;
	}
}

/* Let the player with two dice */
struct Player
{
	int DieA;
	int DieB;
	int Score;
	int TurnTotal; // without draw turn
	bool IsWin;
	std::string Name;
	Player() : DieA(0), DieB(0), Score(0), TurnTotal(0), IsWin(false), Name("Player")
	{
	}
	Player(std::string InName) : DieA(0), DieB(0), Score(0), TurnTotal(0), IsWin(false), Name(InName)
	{
	}

	/*Player roll dice*/
	void RollDice()
	{
		DieA = RollDie();
		DieB = RollDie();
		PrintDice();
	}

	/* Swapping dice and the result */
	void SwapResult(Player& rhs)
	{

		int _DieA, _DieB;
		bool _IsWin;

		_DieA = this->DieA;
		_DieB = this->DieB;
		_IsWin = this->IsWin;
		this->DieA = rhs.DieA;
		this->DieB = rhs.DieB;
		this->IsWin = rhs.IsWin;

		rhs.DieA = _DieA;
		rhs.DieB = _DieB;
		rhs.IsWin = _IsWin;
	}

	/* Print dice results in a line*/
	void PrintDice()
	{
		std::cout << "Die A: " << DieA << " ";
		std::cout << "Die B: " << DieB << std::endl;
	}

	/*Check if Player has double*/
	bool HasDouble()
	{
		return (DieA == DieB);
	}

	/*Get total number of dice*/
	int GetTotal()
	{
		return (DieA + DieB);
	}

	/*Get the bigger number of a die*/
	int TheBigger()
	{
		return (DieA >= DieB ? DieA : DieB);
	}

	bool Wins()
	{
		return IsWin;
	}

	void GiveAward()
	{
		++Score;
		IsWin = false;
	}

	float WinRate()
	{
		if (TurnTotal != 0)
		{
			float _WinRate = (float)Score / (float)TurnTotal;
			return _WinRate;
		}
		return 0.f;
	}
};

/* Let the player decide if to start the next round */
bool WaitingForNextTurn();
/* Starting with the human-roll first, keep swapping the order turn by turn */
void TurnStarts(Player& playerA, Player& playerB);
/* Exam the dice in each player and tell the result*/
void ExamResult(Player& playerA, Player& playerB);

/* Exam win conditions*/
bool IsDoubleWin(Player& playerA, Player& playerB);
bool IsTotalWin(Player& playerA, Player& playerB);
bool IsNumberWin(Player& playerA, Player& playerB);

/* Check the result and score, CHEAT inside*/
void TurnEnds(Player& playerA, Player& playerB);

/* Show the results and score*/
void ShowResult(Player& playerA, Player& playerB);

bool WaitingForNextTurn()
{
	char key_press;
	int ascii_value;

	std::cout << "Press [Enter] for the NEXT TURN, Press [ESC] to quit \n";
	key_press = _getch();
	ascii_value = key_press;
	if (ascii_value == 27) // For ESC
	{
		std::cout << "Now quitting, thanks for playing\n";
		return false;
	}
	else
	{
		std::cout << "NEXT TURN...\n\n";
		return true;
	}
}

void TurnStarts(Player& playerA, Player& playerB)
{
	static bool PlayerAFirst = true;
	if (PlayerAFirst)
	{
		std::cout << playerA.Name << " Rolls <will-not-print> ";
		playerA.RollDice();

		std::cout << playerB.Name << " Rolls <will-not-print> ";
		playerB.RollDice();
	}
	else
	{
		std::cout << playerB.Name << " Rolls <will-not-print> ";
		playerB.RollDice();

		std::cout << playerA.Name << " Rolls <will-not-print> ";
		playerA.RollDice();
	}

	PlayerAFirst = !PlayerAFirst;
}

void ExamResult(Player& playerA, Player& playerB)
{
	if (IsDoubleWin(playerA, playerB))
	{
		TurnEnds(playerA, playerB);
		return;
	}
	if (IsTotalWin(playerA, playerB))
	{
		TurnEnds(playerA, playerB);
		return;
	}
	if (IsNumberWin(playerA, playerB))
	{
		TurnEnds(playerA, playerB);
		return;
	}
	/* for the turn draw like 1,3 vs 1,3 or 2,1 vs 1,2 */
	std::cout << "Turn Draw" << std::endl;
}

bool IsDoubleWin(Player& playerA, Player& playerB)
{
	bool IsHasResult = false;
	if (playerA.HasDouble() || playerB.HasDouble())
	{
		IsHasResult = true;
		if (playerA.HasDouble() && playerB.HasDouble())
		{
			if (playerA.TheBigger() > playerB.TheBigger())
			{
				playerA.IsWin = true;
			}
			else if (playerA.TheBigger() < playerB.TheBigger())
			{
				playerB.IsWin = true;
			}
		}
		else if (playerA.HasDouble())
		{
			playerA.IsWin = true;
		}
		else if (playerB.HasDouble())
		{
			playerB.IsWin = true;
		}
	}
	return IsHasResult;
}

bool IsTotalWin(Player& playerA, Player& playerB)
{
	bool IsHasResult = false;
	if (playerA.GetTotal() != playerB.GetTotal())
	{
		IsHasResult = true;
		if (playerA.GetTotal() > playerB.GetTotal())
		{
			playerA.IsWin = true;
		}
		else if (playerA.GetTotal() < playerB.GetTotal())
		{
			playerB.IsWin = true;
		}
	}
	return IsHasResult;
}

bool IsNumberWin(Player& playerA, Player& playerB)
{
	bool IsHasResult = false;
	if (playerA.TheBigger() != playerB.TheBigger())
	{
		IsHasResult = true;
		if (playerA.TheBigger() > playerB.TheBigger())
		{
			playerA.IsWin = true;
		}
		else if (playerA.TheBigger() < playerB.TheBigger())
		{
			playerB.IsWin = true;
		}
	}
	return IsHasResult;
}

void TurnEnds(Player& playerA, Player& playerB)
{
	if (playerA.Wins() || playerB.Wins())
	{ // It only affect non-draw turns.
		/* When A wins or B wins*/
		if (ShouldThePlayerAWin())
		{
			if (playerB.Wins())
			{
				playerB.SwapResult(playerA);
			}
		}
		else
		{
			if (playerA.Wins())
			{
				playerA.SwapResult(playerB);
			}
		}
	}

	ShowResult(playerA, playerB);
}

void ShowResult(Player& playerA, Player& playerB)
{
	if (!playerA.Wins() && !playerB.Wins())
	{
		std::cout << "Turn Draw" << std::endl;
	}
	else if (playerA.Wins())
	{
		std::cout << playerA.Name << " Rolls ";
		playerA.PrintDice();
		playerA.TurnTotal++;

		std::cout << playerB.Name << " Rolls ";
		playerB.PrintDice();
		playerB.TurnTotal++;

		std::cout << playerA.Name << " Wins " << std::endl;
		playerA.GiveAward();
	}
	else if (playerB.Wins())
	{
		std::cout << playerA.Name << " Rolls ";
		playerA.PrintDice();
		playerA.TurnTotal++;

		std::cout << playerB.Name << " Rolls ";
		playerB.PrintDice();
		playerB.TurnTotal++;

		std::cout << playerB.Name << " Wins " << std::endl;
		playerB.GiveAward();
	}

	std::cout << "Score: " << playerA.Name << ": " << playerA.Score;
	std::cout << " / " << playerB.Name << ": " << playerB.Score << std::endl;
	std::cout << "Winning Rate: " << playerA.Name << ": " << playerA.WinRate();
	std::cout << " / " << playerB.Name << ": " << playerB.WinRate() << std::endl;
}

int main()
{
	int TurnCounter = 0;
	bool isContinue = true;
	// init random seed with time
	std::srand((unsigned int)time(NULL));
	/* Declare two players */
	Player PlayerHuman("The Human"), PlayerNPC("The NPC");

	while (isContinue)
	{
		++TurnCounter;
		std::cout << "TURN - " << TurnCounter << std::endl;

		TurnStarts(PlayerHuman, PlayerNPC);
		ExamResult(PlayerHuman, PlayerNPC);

		isContinue = WaitingForNextTurn();
	}

	return 0;
}
