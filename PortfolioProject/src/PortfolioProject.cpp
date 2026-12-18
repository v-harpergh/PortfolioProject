#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>


struct OceanObject {
	int x;
	int y;
	std::string name;
	std::string description;
	int value;
	bool collected = false;
};

struct Door {
	int x;
	int y;
	int index;
	bool open = false;
};

struct Lever {
	int x;
	int y;
	int index;
};

struct BreakableWall {
	int x;
	int y;
	int durability;
	bool destroyed = false;
};

struct Area {
	std::string name;
	std::vector<std::string> tiles;
	std::vector<OceanObject> objects;
	std::vector<Door> doors;
	std::vector<Lever> levers;
	std::vector<BreakableWall> walls;
};

class Game {
public:
	void run() {
		std::cout << "Ocean Explorer\n";

		while (true) {
			std::cout << "\n1) Start game\n2) Load game\n3) Quit\nChoose an option: ";
			std::string input;

			if (!readInput(input) || input == "3") {
				return;
			}

			if (input == "1") {
				startGame();
			}
			else if (input == "2") {
				if (!loadGame()) {
					std::cout << "Could not load save.portfolio. The file is missing or invalid.\n";
					continue;
				}

				std::cout << "Game loaded.\n";
				if (!surfaceMenu()) {
					return;
				}
			}
			else {
				std::cout << "Please enter 1, 2, or 3.\n";
				continue;
			}

			if (!explore()) {
				return;
			}
		}
	}

private:
	int maxOxygen_ = 30;
	int cameraSize_ = 7;
	int strength_ = 1;

	std::vector<Area> areas_;
	int currentArea_ = 0;

	std::vector<OceanObject> cargo_;

	int playerX_ = 5;
	int playerY_ = 0;
	int oxygen_ = maxOxygen_;
	int totalEarnings_ = 0;

	void createAreas() {
		Area ocean;
		ocean.name = "Open ocean";
		ocean.tiles = {
		"~~~~~~~~~~~~~~~~~~~~",
		"                    ",
		"        ##          ",
		"        ###     ##  ",
		"   ##           ##  ",
		"   ###              ",
		"           ###      ",
		"           ##       ",
		" ##              ###",
		" ###    ##        ##",
		"        ###         ",
		"    ##        ##    ",
		"    ###       ## #  ",
		"               # #  ",
		"####### ############"
		};

		ocean.tiles[6][5] = 'O';
		ocean.tiles[10][7] = 'O';
		ocean.tiles[10][16] = 'O';
		ocean.walls = { { 5, 2, 1 }, { 16, 12, 2 } };

		ocean.objects = {
			{ 5, 3, "Gold coin", "A gold coin lies in the sand.", 5 },
			{ 1, 6, "Pearl", "A pearl rests in an open shell.", 25 },
			{ 10, 5, "Bronze sword", "An old bronze sword lies among the rocks.", 80 },
			{ 17, 7, "Silver cup", "A silver cup has fallen from a wreck.", 40 },
			{ 7, 12, "Treasure chest", "A small chest contains gold.", 150 },
			{ 16, 13, "Jeweled crown", "A crown lies on the seafloor.", 200 },
			{ 2, 3, "Skeleton", "A skeleton rests beside a broken anchor.", 0 },
			{ 13, 9, "Strange plant", "A blue plant sways in the current.", 0 },
			{ 10, 13, "Shipwreck", "A wooden shipwreck is home to tiny fish.", 0 }
		};

		Area ruins;
		ruins.name = "Sunken ruins";
		ruins.tiles = {
			"####### ############",
			"#         #    ### #",
			"#         #    # # #",
			"#  ##     #    # # #",
			"#                  #",
			"#         #   ##   #",
			"#         #   ##   #",
			"#  ###    #        #",
			"#         #        #",
			"#         #        #",
			"#                  #",
			"#         #        #",
			"#   ##    #        #",
			"#         #        #",
			"####################"
		};

		ruins.tiles[2][7] = 'O';
		ruins.tiles[8][5] = 'O';
		ruins.tiles[4][14] = 'O';
		ruins.tiles[11][14] = 'O';

		ruins.objects = {
			{ 3, 5, "Stone tablet", "A tablet bears an unreadable inscription.", 0 },
			{ 2, 10, "Broken statue", "A statue lies beside a fallen column.", 0 },
			{ 6, 4, "Ancient coin", "A coin bears the image of a ruined city.", 60 },
			{ 7, 12, "Ceremonial bowl", "A bronze bowl rests on a pedestal.", 100 },
			{ 16, 2, "Golden idol", "A gold figure stands in a stone alcove.", 250 },
			{ 16, 12, "Royal seal", "A royal seal lies beneath a broken arch.", 175 }
		};
		ruins.doors = { { 10, 4, 1 }, { 10, 10, 1 } };
		ruins.levers = { { 8, 4, 1 }, { 12, 10, 1 } };
		ruins.walls = { { 16, 3, 3 } };

		areas_ = { ocean, ruins };
	}

	bool readInput(std::string& input) const {
		if (!std::getline(std::cin, input)) {
			return false;
		}

		const auto first = input.find_first_not_of(" \t\r");

		if (first == std::string::npos) {
			input.clear();
			return true;
		}

		const auto last = input.find_last_not_of(" \t\r");
		input = input.substr(first, last - first + 1);

		for (char& character : input) {
			character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
		}

		return true;
	}

	void startGame() {
		maxOxygen_ = 30;
		cameraSize_ = 7;
		strength_ = 1;
		currentArea_ = 0;
		playerX_ = 5;
		playerY_ = 0;
		oxygen_ = maxOxygen_;
		totalEarnings_ = 0;

		cargo_.clear();
		createAreas();

		std::cout << "\nW/A/S/D: move | i: inspect adjacent objects | menu: end game\n\n"
			<< "@: submarine | ~: surface | #: wall | *: treasure | ?: scenery\n"
			<< "O: oxygen bubble | %: closed door | /: lever | open doors appear as water\n\n"
			<< "Use i (inspect) beside a lever to toggle its doors. Bubbles refill oxygen without banking treasure.\n"
			<< "A gap in the seafloor will lead you to the ruins.\n\n"
			<< "X: inspect for durability, then move into the wall to break it if strong enough.\n"
			<< "Return to the surface to bank treasure, buy upgrades and save.\n";
	}

	// little toy "encryption" i made for fun
	void applyXor(int& value, int& keyIndex) const {
		static const std::string key = "We_WErE_NoT_THe_fiRsT_TO_DIVE";
		char* bytes = reinterpret_cast<char*>(&value);

		for (int i = 0; i < static_cast<int>(sizeof(value)); ++i) {
			bytes[i] ^= key[keyIndex];
			keyIndex = (keyIndex + 1) % key.size();
		}
	}

	bool saveGame() const {
		std::ofstream file("save.portfolio", std::ios::binary);
		if (!file) {
			return false;
		}

		int keyIndex = 0;
		auto writeInt = [&](int value) {
			applyXor(value, keyIndex);
			file.write(reinterpret_cast<const char*>(&value), sizeof(value));
		};

		writeInt(currentArea_);
		writeInt(playerX_);
		writeInt(playerY_);
		writeInt(maxOxygen_);
		writeInt(oxygen_);
		writeInt(cameraSize_);
		writeInt(strength_);
		writeInt(totalEarnings_);

		for (const auto& area : areas_) {
			for (const auto& object : area.objects) {
				writeInt(object.collected);
			}

			for (const auto& door : area.doors) {
				writeInt(door.open);
			}

			for (const auto& wall : area.walls) {
				writeInt(wall.destroyed);
			}
		}

		file.close();
		return !file.fail();
	}

	bool loadGame() {
		std::ifstream file("save.portfolio", std::ios::binary);
		if (!file) {
			return false;
		}

		int keyIndex = 0;
		auto readInt = [&]() {
			int value = 0;
			file.read(reinterpret_cast<char*>(&value), sizeof(value));
			applyXor(value, keyIndex);
			return value;
		};

		createAreas();
		cargo_.clear();
		currentArea_ = readInt();
		playerX_ = readInt();
		playerY_ = readInt();
		maxOxygen_ = readInt();
		oxygen_ = readInt();
		cameraSize_ = readInt();
		strength_ = readInt();
		totalEarnings_ = readInt();

		if (currentArea_ != 0 || playerY_ != 0 || playerX_ < 0 || playerX_ >= static_cast<int>(areas_[0].tiles[0].size()) ||
			maxOxygen_ < 30 || maxOxygen_ > 60 || maxOxygen_ % 10 != 0 || oxygen_ != maxOxygen_ ||
			cameraSize_ < 7 || cameraSize_ > 13 || cameraSize_ % 2 == 0 ||
			strength_ < 1 || strength_ > 3 || totalEarnings_ < 0) {
			return false;
		}

		for (auto& area : areas_) {
			for (auto& object : area.objects) {
				object.collected = readInt() != 0;
			}

			for (auto& door : area.doors) {
				door.open = readInt() != 0;
			}

			for (auto& wall : area.walls) {
				wall.destroyed = readInt() != 0;
			}
		}

		return !file.fail();
	}

	void buyUpgrade(int& stat, int increase, int maximum, int cost) {
		if (stat >= maximum) {
			std::cout << "Already at maximum.\n";
		}
		else if (totalEarnings_ < cost) {
			std::cout << "Not enough money.\n";
		}
		else {
			stat += increase;
			totalEarnings_ -= cost;
			std::cout << "Upgrade purchased.\n";
		}
	}

	bool surfaceMenu() {
		while (true) {
			std::cout << "\nSurface\nAvailable money: $" << totalEarnings_
				<< "\nMaximum oxygen: " << maxOxygen_
				<< "\nCamera size: " << cameraSize_ << 'x' << cameraSize_
				<< "\nStrength: " << strength_ << "\n\n"
				<< "1) Increase oxygen by 10 ($50)\n"
				<< "2) Increase camera width and height by 2 ($75)\n"
				<< "3) Increase strength by 1 ($100)\n"
				<< "4) Save game\n5) Continue exploring\nChoose an option: ";

			std::string input;
			if (!readInput(input)) {
				return false;
			}

			if (input == "1") {
				buyUpgrade(maxOxygen_, 10, 60, 50);
				oxygen_ = maxOxygen_;
			}
			else if (input == "2") {
				buyUpgrade(cameraSize_, 2, 13, 75);
			}
			else if (input == "3") {
				buyUpgrade(strength_, 1, 3, 100);
			}
			else if (input == "4") {
				std::cout << (saveGame() ? "Game saved.\n" : "Could not save game.\n");
			}
			else if (input == "5") {
				return true;
			}
			else {
				std::cout << "Please enter a number from 1 to 5.\n";
			}
		}
	}

	void display() const {
		const auto& area = areas_[currentArea_];
		const auto& level_ = area.tiles;

		const int width = static_cast<int>(level_[0].size());
		const int height = static_cast<int>(level_.size());

		const int left = std::clamp(playerX_ - cameraSize_ / 2, 0, width - cameraSize_);
		const int top = std::clamp(playerY_ - cameraSize_ / 2, 0, height - cameraSize_);

		std::cout << '\n' << area.name << '\n';
		std::cout << "Oxygen: " << oxygen_ << '/' << maxOxygen_ << "\nTotal earnings: $" << totalEarnings_ << "\n\n";

		for (int y = top; y < top + cameraSize_; ++y) {
			for (int x = left; x < left + cameraSize_; ++x) {
				char tile = level_[y][x];

				for (const auto& object : area.objects) {
					if (!object.collected && object.x == x && object.y == y) {
						tile = object.value > 0 ? '*' : '?';
					}
				}

				for (const auto& wall : area.walls) {
					if (!wall.destroyed && wall.x == x && wall.y == y) {
						tile = 'X';
					}
				}

				for (const auto& door : area.doors) {
					if (door.x == x && door.y == y && !door.open) {
						tile = '%';
					}
				}

				for (const auto& lever : area.levers) {
					if (lever.x == x && lever.y == y) {
						tile = '/';
					}
				}

				std::cout << (x == playerX_ && y == playerY_ ? '@' : tile);
			}

			std::cout << '\n';
		}

	}

	void inspect() {
		bool found = false;
		auto& area = areas_[currentArea_];

		for (const auto& wall : area.walls) {
			if (!wall.destroyed && std::max(std::abs(wall.x - playerX_), std::abs(wall.y - playerY_)) == 1) {
				found = true;
				std::cout << "This wall has a durability of " << wall.durability << ". Your strength is " << strength_ << ".\n";
			}
		}

		for (const auto& door : area.doors) {
			if (std::max(std::abs(door.x - playerX_), std::abs(door.y - playerY_)) == 1) {
				found = true;
				std::cout << "Door " << door.index << (door.open ? " is open.\n" : " is closed.\n");
			}
		}

		for (const auto& lever : area.levers) {
			if (std::max(std::abs(lever.x - playerX_), std::abs(lever.y - playerY_)) != 1) {
				continue;
			}

			found = true;
			bool occupied = false;

			for (const auto& door : area.doors) {
				if (door.index == lever.index && door.x == playerX_ && door.y == playerY_) {
					occupied = true;
				}
			}

			if (occupied) {
				std::cout << "Move out of the doorway before closing the doors.\n";
				continue;
			}

			bool open = false;

			for (auto& door : area.doors) {
				if (door.index == lever.index) {
					door.open = !door.open;
					open = door.open;
				}
			}

			std::cout << "Lever " << lever.index << " used. Doors have been " << (open ? "opened.\n" : "closed.\n");
		}

		for (auto& object : area.objects) {
			const int distance = std::max(std::abs(object.x - playerX_), std::abs(object.y - playerY_));

			if (object.collected || distance != 1) {
				continue;
			}

			found = true;
			std::cout << object.name << ": " << object.description << '\n';

			if (object.value > 0) {
				object.collected = true;
				cargo_.push_back(object);
				std::cout << "Collected " << object.name << ". Value: $" << object.value << '\n';
			}
		}

		if (!found) {
			std::cout << "No objects nearby.\n";
		}
	}

	void reachSurface() {
		oxygen_ = maxOxygen_;
		std::cout << "Surface reached. Oxygen refilled.\n";

		int descentEarnings = 0;

		for (const auto& object : cargo_) {
			std::cout << object.name << ": +$" << object.value << '\n';
			descentEarnings += object.value;
		}

		totalEarnings_ += descentEarnings;
		cargo_.clear();

		std::cout << "Earnings this descent: +$" << descentEarnings << "\nTotal earnings: $" << totalEarnings_ << '\n';
	}

	bool move(int dx, int dy) {
		int x = playerX_ + dx;
		int y = playerY_ + dy;
		int nextArea = currentArea_;

		if (currentArea_ == 0 && y == static_cast<int>(areas_[0].tiles.size()) && x == 7) {
			nextArea = 1;
			y = 0;
		}
		else if (currentArea_ == 1 && y == -1 && x == 7) {
			nextArea = 0;
			y = static_cast<int>(areas_[0].tiles.size()) - 1;
		}

		auto& area = areas_[nextArea];

		if (y < 0 || y >= static_cast<int>(area.tiles.size()) ||
			x < 0 || x >= static_cast<int>(area.tiles[0].size())) {
			std::cout << "Move blocked by the world border.\n";
			return false;
		}

		if (area.tiles[y][x] == '#') {
			std::cout << "Move blocked by a wall.\n";
			return false;
		}

		for (const auto& door : area.doors) {
			if (door.x == x && door.y == y && !door.open) {
				std::cout << "Move blocked by a closed door.\n";
				return false;
			}
		}

		for (auto& wall : area.walls) {
			if (wall.destroyed || wall.x != x || wall.y != y) {
				continue;
			}

			if (strength_ < wall.durability) {
				std::cout << "You need strength " << wall.durability << " to break this wall.\n";
				return false;
			}

			wall.destroyed = true;
			std::cout << "Wall destroyed.\n";
		}

		if (nextArea != currentArea_) {
			std::cout << "Entering " << area.name << ".\n";
		}

		currentArea_ = nextArea;
		playerX_ = x;
		playerY_ = y;
		if (currentArea_ != 0 || playerY_ > 0) {
			--oxygen_;
		}

		if (area.tiles[y][x] == 'O') {
			oxygen_ = maxOxygen_;
			std::cout << "Oxygen bubble reached. Oxygen refilled.\n";
		}

		return true;
	}

	bool explore() {
		display();

		while (oxygen_ > 0) {
			std::cout << "------------------\n";
			std::cout << "Enter a move: ";
			std::string input;

			if (!readInput(input)) {
				return false;
			}


			if (input == "menu") {
				std::cout << "Game ended. Unbanked treasure is lost.\n";
				return true;
			}

			if (input == "i") {
				inspect();
				display();
				continue;
			}

			bool moved = false;
			const bool underwater = currentArea_ != 0 || playerY_ > 0;

			if (input == "w") {
				moved = move(0, -1);
			}
			else if (input == "a") {
				moved = move(-1, 0);
			}
			else if (input == "s") {
				moved = move(0, 1);
			}
			else if (input == "d") {
				moved = move(1, 0);
			}
			else {
				std::cout << "Enter W, A, S, D, i, or menu.\n";
			}

			if (moved) {
				if (underwater && currentArea_ == 0 && playerY_ == 0) {
					reachSurface();
					if (!surfaceMenu()) {
						return false;
					}
				}

				display();
			}
		}

		std::cout << "Oxygen depleted. Your treasure is lost.\n" << "Final earnings: $" << totalEarnings_ << '\n';

		return true;
	}
};

int main()
{
	Game game;
	game.run();
}
