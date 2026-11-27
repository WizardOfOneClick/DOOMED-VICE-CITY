#include <iostream>
#include <fstream>
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

int screen_x = 1136;
int screen_y = 896;

// Loads 80 sprite frames from Data/ (hart_01.png .. hart_80.png), falling back to fallbackTex if missing
void load_sprite_frames(Texture frames[80], Texture& fallbackTex)
{
	const char* paths[80] = {
		"Data/hart_01.png", "Data/hart_02.png", "Data/hart_03.png", "Data/hart_04.png", "Data/hart_05.png",
		"Data/hart_06.png", "Data/hart_07.png", "Data/hart_08.png", "Data/hart_09.png", "Data/hart_10.png",
		"Data/hart_11.png", "Data/hart_12.png", "Data/hart_13.png", "Data/hart_14.png", "Data/hart_15.png",
		"Data/hart_16.png", "Data/hart_17.png", "Data/hart_18.png", "Data/hart_19.png", "Data/hart_20.png",
		"Data/hart_21.png", "Data/hart_22.png", "Data/hart_23.png", "Data/hart_24.png", "Data/hart_25.png",
		"Data/hart_26.png", "Data/hart_27.png", "Data/hart_28.png", "Data/hart_29.png", "Data/hart_30.png",
		"Data/hart_31.png", "Data/hart_32.png", "Data/hart_33.png", "Data/hart_34.png", "Data/hart_35.png",
		"Data/hart_36.png", "Data/hart_37.png", "Data/hart_38.png", "Data/hart_39.png", "Data/hart_40.png",
		"Data/hart_41.png", "Data/hart_42.png", "Data/hart_43.png", "Data/hart_44.png", "Data/hart_45.png",
		"Data/hart_46.png", "Data/hart_47.png", "Data/hart_48.png", "Data/hart_49.png", "Data/hart_50.png",
		"Data/hart_51.png", "Data/hart_52.png", "Data/hart_53.png", "Data/hart_54.png", "Data/hart_55.png",
		"Data/hart_56.png", "Data/hart_57.png", "Data/hart_58.png", "Data/hart_59.png", "Data/hart_60.png",
		"Data/hart_61.png", "Data/hart_62.png", "Data/hart_63.png", "Data/hart_64.png", "Data/hart_65.png",
		"Data/hart_66.png", "Data/hart_67.png", "Data/hart_68.png", "Data/hart_69.png", "Data/hart_70.png",
		"Data/hart_71.png", "Data/hart_72.png", "Data/hart_73.png", "Data/hart_74.png", "Data/hart_75.png",
		"Data/hart_76.png", "Data/hart_77.png", "Data/hart_78.png", "Data/hart_79.png", "Data/hart_80.png"
	};

	for (int i = 0; i < 80; i++)
	{
		if (!frames[i].loadFromFile(paths[i]))
		{
			frames[i] = fallbackTex;
		}
	}
}

// Dedicated function for standing & running movement + frame switching
void move_and_animate_run(int move_dir, int& anim_state, int& facing, int& frame_index, int& frame_tick, int frame_delay, float run_speed, float& player_x)
{
	switch (move_dir)
	{
	case -1:
		facing = -1;
		player_x -= run_speed;
		if (anim_state != 1)
		{
			anim_state = 1;
			frame_index = 1;
			frame_tick = 0;
		}
		break;

	case 1:
		facing = 1;
		player_x += run_speed;
		if (anim_state != 1)
		{
			anim_state = 1;
			frame_index = 1;
			frame_tick = 0;
		}
		break;

	default:
		anim_state = 0;
		frame_index = 0;
		frame_tick = 0;
		break;
	}

	switch (anim_state)
	{
	case 1:
		frame_tick++;
		if (frame_tick >= frame_delay)
		{
			frame_tick = 0;
			frame_index++;
			if (frame_index > 5)
			{
				frame_index = 1;
			}
		}
		break;

	default:
		frame_index = 0;
		break;
	}
}

// Dedicated function for crouching & crouch-running movement + frame switching
void move_and_animate_crouch(int move_dir, int& anim_state, int& facing, int& frame_index, int& frame_tick, int frame_delay, float crouch_speed, float& player_x)
{
	switch (move_dir)
	{
	case -1:
		facing = -1;
		player_x -= crouch_speed;
		if (anim_state != 3)
		{
			anim_state = 3;
			frame_index = 8;
			frame_tick = 0;
		}
		break;

	case 1:
		facing = 1;
		player_x += crouch_speed;
		if (anim_state != 3)
		{
			anim_state = 3;
			frame_index = 8;
			frame_tick = 0;
		}
		break;

	default:
		if (anim_state != 2)
		{
			anim_state = 2;
			frame_index = 6;
			frame_tick = 0;
		}
		break;
	}

	switch (anim_state)
	{
	case 3:
		frame_tick++;
		if (frame_tick >= frame_delay)
		{
			frame_tick = 0;
			frame_index++;
			if (frame_index > 12)
			{
				frame_index = 9;
			}
		}
		break;

	default:
		frame_index = 6;
		break;
	}
}

void show_jump(bool onGround, int& frame_index)
{
	if (!onGround)
	{
		frame_index = 5;
	}
}

// Checks for tile #.
bool is_block(float x, float y, int cell_size, int height, int width, char** lvl)
{
	// so that player doesn't go outside the screen.
	if (x < 0 || y < 0) return true;

	// converting x and y to row and column
	int col = (int)x / cell_size;
	int row = (int)y / cell_size;
	// Validation for row and column to be within the level bounds
	if (row < 0 || row >= height || col < 0 || col >= width) return false;
	// if true, then the player is on a block, otherwise not.
	return lvl[row][col] == '#';
}

void display_level(RenderWindow& window, char** lvl, Texture& bgTex, Sprite& bgSprite, Texture& blockTexture, Sprite& blockSprite, const int height, const int width, const int cell_size, const int hud_height)
{
	window.draw(bgSprite);

	for (int i = 0; i < height; i += 1)
	{
		for (int j = 0; j < width; j += 1)
		{
			if (lvl[i][j] == '#')
			{
				blockSprite.setPosition(j * cell_size, i * cell_size + hud_height);
				window.draw(blockSprite);
			}
		}
	}
}

// Logic for player gravity and collision detection with the ground.
void player_gravity(char** lvl, float& offset_y, float& velocityY, bool& onGround, const float& gravity, float& terminal_Velocity, float& player_x, float& player_y, const int cell_size, int& Pheight, int& Pwidth, const int height, const int width)
{
	// Update player position based on current vertical velocity
	player_y += velocityY;
	offset_y = player_y;

	float foot_y = player_y + Pheight + 1;

	// If there is a block under the player, set onGround to true and reset velocityY to 0
	bool hit_floor = is_block(player_x + 5, foot_y, cell_size, height, width, lvl) ||
		is_block(player_x + Pwidth / 2, foot_y, cell_size, height, width, lvl) ||
		is_block(player_x + Pwidth - 5, foot_y, cell_size, height, width, lvl);

	if (hit_floor && velocityY >= 0)
	{
		int row = (int)(player_y + Pheight) / cell_size;
		// Fit the player on top of the block
		player_y = (float)(row * cell_size - Pheight);
		velocityY = 0;
		onGround = true;
	}
	else
	{
		onGround = false;
		// Apply gravity to the player's vertical velocity but limit it to air drag
		velocityY += gravity;
		// Max falling speed limit
		if (velocityY > terminal_Velocity) velocityY = terminal_Velocity;
	}
}

int main()
{
	RenderWindow window(VideoMode(screen_x, screen_y), "VICE: Project Doom", Style::Resize);
	window.setVerticalSyncEnabled(true);
	window.setFramerateLimit(60);

	// level specifics
	const int cell_size = 64;
	const int hud_height = 64;
	const int height = 13;
	const int width = 18;
	char** lvl;

	Font hudFont;
	if (!hudFont.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"))
	{
		cerr << "Failed to load the HUD font." << endl;
		return 1;
	}

	Text scoreboard;
	scoreboard.setFont(hudFont);
	scoreboard.setString("HEALTH:          COINS:          TIME:");
	scoreboard.setCharacterSize(22);
	scoreboard.setFillColor(Color::White);
	scoreboard.setPosition(24, 16);

	// level and background textures and sprites
	Texture bgTex;
	Sprite bgSprite;
	Texture blockTexture;
	Sprite blockSprite;

	bgTex.loadFromFile("Data/bg.png");
	bgSprite.setTexture(bgTex);
	bgSprite.setPosition(0, 0);

	blockTexture.loadFromFile("Data/block1.png");
	blockSprite.setTexture(blockTexture);

	// Music initialisation
	Music lvlMusic;

	lvlMusic.openFromFile("Data/mus.ogg");
	lvlMusic.setVolume(20);
	lvlMusic.play();
	lvlMusic.setLoop(true);

	// player data
	float player_x = 780;
	float player_y = 60;
	float speed = 4.0f;      // Left/right walk speed
	float crouch_speed = 2.0f;
	float jump_power = -14.0f; // Upar jump karne ki speed
	const float gravity = 1;

	int move_dir = 0;
	int crouch_held = 0;
	int anim_state = 0;
	int facing = 1;
	int frame_index = 0;
	int frame_tick = 0;
	int frame_delay = 6;
	float base_scale_x = 3.0f;
	float base_scale_y = 3.0f;

	Texture PlayerTexture;
	Sprite PlayerSprite;

	bool onGround = false;

	float offset_y = 0;
	float velocityY = 0;

	float terminal_Velocity = 20;

	int PlayerHeight = 96;
	int PlayerWidth = 54;

	PlayerTexture.loadFromFile("Data/player.png");
	PlayerSprite.setTexture(PlayerTexture);
	PlayerSprite.setScale(base_scale_x, base_scale_y);
	PlayerSprite.setPosition(player_x, player_y);

	Texture spriteFrames[80];
	load_sprite_frames(spriteFrames, PlayerTexture);

	// creating level array
	lvl = new char* [height];
	for (int i = 0; i < height; i += 1)
	{
		lvl[i] = new char[width];
		for (int j = 0; j < width; j += 1)
		{
			// blank spaces for the level
			lvl[i][j] = ' ';
		}
	}

	for (int j = 0; j < width; j += 1)
	{
		// for bottom row fill with blocks
		lvl[height - 1][j] = '#';
	}

	Event ev;
	// main loop
	while (window.isOpen())
	{
		while (window.pollEvent(ev))
		{
			if (ev.type == Event::Closed)
			{
				window.close();
			}

			if (ev.type == Event::KeyPressed)
			{
			}
		}

		// pressing escape to close
		if (Keyboard::isKeyPressed(Keyboard::Escape))
		{
			window.close();
		}

		// Moving left and right + crouching
		// Return to x position if there is a block on the side
		float old_x = player_x;

		bool left_held = Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A);
		bool right_held = Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D);
		crouch_held = (Keyboard::isKeyPressed(Keyboard::Down) || Keyboard::isKeyPressed(Keyboard::S) || Keyboard::isKeyPressed(Keyboard::LControl)) ? 1 : 0;

		if (left_held && !right_held)
			move_dir = -1;
		else if (right_held && !left_held)
			move_dir = 1;
		else
			move_dir = 0;

		switch (crouch_held)
		{
		case 1:
			move_and_animate_crouch(move_dir, anim_state, facing, frame_index, frame_tick, frame_delay, crouch_speed, player_x);
			break;
		default:
			move_and_animate_run(move_dir, anim_state, facing, frame_index, frame_tick, frame_delay, speed, player_x);
			break;
		}

		if (frame_index < 0) frame_index = 0;
		if (frame_index > 79) frame_index = 79;

		// Keeping the player within the screen boundary edges
		if (player_x < 0) player_x = 0;
		if (player_x > screen_x - PlayerWidth) player_x = (float)(screen_x - PlayerWidth);

		// Placing the player on the block if there is a block under the player
		float mid_y = player_y + PlayerHeight / 2;
		float bot_y = player_y + PlayerHeight - 5;
		if (is_block(player_x, mid_y, cell_size, height, width, lvl) ||
			is_block(player_x + PlayerWidth, mid_y, cell_size, height, width, lvl) ||
			is_block(player_x, bot_y, cell_size, height, width, lvl) ||
			is_block(player_x + PlayerWidth, bot_y, cell_size, height, width, lvl))
		{
			player_x = old_x;
		}

		// Jumping logic: If the player is on the ground and presses the jump key vertical velocity is set to jump_power and player is updated not on the ground anymore.
		bool want_jump = Keyboard::isKeyPressed(Keyboard::Space) ||
			Keyboard::isKeyPressed(Keyboard::W) ||
			Keyboard::isKeyPressed(Keyboard::Up);
		if (want_jump && onGround)
		{
			velocityY = jump_power; // Upar jump start
			onGround = false;
		}

		window.clear();

		display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, height, width, cell_size, hud_height);
		player_gravity(lvl, offset_y, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y, cell_size, PlayerHeight, PlayerWidth, height, width);
		show_jump(onGround, frame_index);

		PlayerSprite.setTexture(spriteFrames[frame_index], true);
		float sprite_y = player_y + PlayerHeight - spriteFrames[frame_index].getSize().y * base_scale_y + hud_height;
		if (facing == -1)
		{
			PlayerSprite.setScale(-base_scale_x, base_scale_y);
			PlayerSprite.setPosition(player_x + PlayerWidth, sprite_y);
		}
		else
		{
			PlayerSprite.setScale(base_scale_x, base_scale_y);
			PlayerSprite.setPosition(player_x, sprite_y);
		}
		window.draw(PlayerSprite);
		window.draw(scoreboard);

		window.display();
	}

	// stopping music and deleting level array
	lvlMusic.stop();
	for (int i = 0; i < height; i++)
	{
		delete[] lvl[i];
	}
	delete[] lvl;

	return 0;
}
