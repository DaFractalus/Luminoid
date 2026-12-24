#include "GameEngine.hpp"

int main()
{
	std::cout << "main() is on! Quickly gonna start-up the simulation...\n";
	std::cout << "		| LUMINOID |\n\n";

	int exitCode = -1;
	{
		auto game = Engine::GameEngine(true);
		exitCode = game.Run();
	}

	std::cout << "\n ~ Adios ...\n";
	return exitCode;
}
