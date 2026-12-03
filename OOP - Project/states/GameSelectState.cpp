#include "GameSelectState.h"
#include "StringFunctionsForFiles.h"
#include <string>
#include <vector>
#include <iostream>
#include "SafeInputReading.h"
#include "StringHelpers.h"
#include "GameState.h"
#include <fstream>
#include <stdexcept>


GameSelectState::GameSelectState(const std::string& nameOfAccount)
{
	std::ifstream account(nameOfAccount, std::ios::binary);
	if (!account.is_open())
	{
		throw std::exception();
	}

	this->password = readString(account);

	this->nameOfAccount = nameOfAccount;

	try
	{
		readStrings(account, this->nameOfGames);
	}
	catch (...)
	{
		account.close();
		throw;
	}
	account.close();
}

bool GameSelectState::storeAccount()const
{
	std::ofstream storeAccount(this->nameOfAccount, std::ios::binary);
	if (!storeAccount.is_open())
	{
		return false;
	}

	try
	{
		writeString(storeAccount, this->password);
		writeStrings(storeAccount, this->nameOfGames);

	}
	catch (...)
	{
		storeAccount.close();
		return false;
	}
	
	return true;
}
int GameSelectState::display()
{
	while (true)
	{
		std::cout << "Choose option:\n";
		std::cout << "1.Create new game\n";
		std::cout << "2.Load game\n";
		std::cout << "3.Show all games\n";
		std::cout << "4.Save and quit\n";

		int action = 0;
		
		if (!readValidInt(1, 4, action))
		{
			if (!tryAgain("Invalid input"))
			{
				return 4;
			}
			else
			{
				continue;
			}
		}

		switch (action)
		{
		case 1:
			createNewGame();
			continue;
		case 2:
			if (this->nameOfGames.size() == 0)
			{
				std::cout << "No games exist\n";
				continue;
			}
			return 2;
		case 3: 
			printGames();
			continue;
		case 4:
			return 4;
		}
		
	}
} 
SystemState* GameSelectState::execute(int action)
{
	newScreen();
	switch (action)
	{
	case 2:
	{
		std::string selectedGame = selectGame();
		if (selectedGame.empty())
		{
			return nullptr;
		}
		return new (std::nothrow) GameState(selectedGame);
	}
	case 4:
		if (!storeAccount())
		{
			if (!tryAgain("Error occurred while saving data"))
			{
				changeState();
			}
		}
		else
		{
			changeState();
		}
		
		return nullptr;
	}
}

void GameSelectState::printGames()const
{
	size_t size = this->nameOfGames.size();
	if (size == 0)
	{
		std::cout << "No games" << "\n\n\n";
		return;
	}
	for (size_t i = 0; i < size; ++i)
	{
		std::cout << this->nameOfGames[i] << '\n';
	}
	std::cout << "\n\n\n";
}


void GameSelectState::createNewGame()
{
	while (true)
	{
		std::string nameOfGame = getString("name");

		if (!isNameValid(nameOfGame))
		{
			if (tryAgain("Invalid name"))
			{
				continue;
			}
			else
			{
				return;
			}
		}
		
		bool errorOccurred = false;

		for (size_t i = 0; i < nameOfGames.size(); ++i)
		{
			if (areEqual(nameOfGame , nameOfGames[i]))
			{
				errorOccurred = true;
				if (!tryAgain("Game with this name already exists"))
				{
					return;
				}
				break;
			}
		}

		if (errorOccurred)
		{
			continue;
		}

		if (createFileForGame(nameOfGame))
		{
			this->nameOfGames.push_back(nameOfGame);
		}
		else if (tryAgain("Could not create game"))
		{
			continue;
		}
		
		
		
		return;
	}
}

bool GameSelectState::createFileForGame(const std::string& nameOfGame)const
{
	std::ofstream newFile(nameOfGame, std::ios::binary);
	if (!newFile.is_open())
	{
		return false;
	}

	uint32_t initialNumberOfHeroes = 0;
	newFile.write(reinterpret_cast<const char*>(&initialNumberOfHeroes), sizeof(initialNumberOfHeroes));

	if (!newFile)
	{
		newFile.close();
		std::remove(nameOfGame.c_str());
		return false;
	}


	std::ifstream fileWithDungeons("allDungeons/dungeons", std::ios::binary);
	if (!fileWithDungeons.is_open())
	{
		newFile.close();
		std::remove(nameOfGame.c_str());
		return false;
	}

	uint32_t numberOfDungeons = 0;
	fileWithDungeons.read(reinterpret_cast<char*>(&numberOfDungeons), sizeof(numberOfDungeons));
	newFile.write(reinterpret_cast<const char*>(&numberOfDungeons), sizeof(numberOfDungeons));
	for (uint32_t i = 0; i < numberOfDungeons; ++i)
	{
		const std::string toAdd = readString(fileWithDungeons);
		writeString(newFile , toAdd);

		if (!fileWithDungeons || !newFile)
		{
			newFile.close();
			fileWithDungeons.close();
			std::remove(nameOfGame.c_str());
			return false;
		}
	}

	fileWithDungeons.close();
	uint32_t initialNumberOfCompletedDungeons = 0;
	newFile.write(reinterpret_cast<const char*>(&initialNumberOfCompletedDungeons), sizeof(initialNumberOfCompletedDungeons));

	if (!newFile)
	{
		newFile.close();
		std::remove(nameOfGame.c_str());
		return false;
	}

	newFile.close();

	return true;
}

std::string GameSelectState::selectGame()const
{
	std::string newGame;
	while (true)
	{
		std::cout << "Games:\n";
		printGames();
		newGame = getString("which game to play");

		if (!doesStringExist(newGame , this->nameOfGames))
		{
			if (tryAgain("No game with that name exists"))
			{
				continue;
			}
			else
			{
				newGame.clear();
				return newGame;
			}
		}

		return newGame;
	}
}