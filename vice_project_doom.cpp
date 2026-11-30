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

// Checks for solid tiles ('#' = block, 'S' = steel block) using grid coordinates (x, y relative to level area).
bool is_block(float x, float y, int cell_size, int height, int width, char** lvl)
{
	if (x < 0 || y < 0) return true;

	int col = (int)x / cell_size;
	int row = (int)y / cell_size;
	if (row < 0 || row >= height || col < 0 || col >= width) return false;

	return (lvl[row][col] == '#' || lvl[row][col] == 'S');
}

bool place_steel_route_backtracking(char** lvl, int column, int previous_row, int end_column,
	const int minimum_row, const int maximum_row, const int cell_size, const int player_width,
	const float max_jump_height, const float max_jump_distance)
{
	// Reaching the final column means every platform in the route was placed successfully.
	if (column < end_column)
	{
		return true;
	}

	// Use a repeatable formula for the preferred height, then try nearby rows as alternatives.
	int row_count = maximum_row - minimum_row + 1;
	int formula_row = minimum_row + (column * 5 + column / 3) % row_count;
	int candidates[3] = { formula_row, formula_row - 1, formula_row + 1 };
	int horizontal_gap = cell_size - player_width;
	if (horizontal_gap < 0) horizontal_gap = 0;

	for (int i = 0; i < 3; i++)
	{
		int row = candidates[i];
		if (row < minimum_row || row > maximum_row) continue;

		bool duplicate = false;
		for (int j = 0; j < i; j++)
		{
			if (candidates[j] == row) duplicate = true;
		}
		if (duplicate) continue;

		// Reject steps that are too high to jump to, too far away, or lack headroom.
		float rise = (previous_row - row) * cell_size;
		if (rise > max_jump_height || horizontal_gap > max_jump_distance) continue;
		if (lvl[row][column] != ' ' || lvl[row - 1][column] != ' ' || lvl[row - 2][column] != ' ')
		{
			continue;
		}

		lvl[row][column] = 'S';
		// Continue toward the end; undo this tile if the remaining route cannot be completed.
		if (column == end_column ||
			place_steel_route_backtracking(lvl, column - 1, row, end_column,
				minimum_row, maximum_row, cell_size, player_width, max_jump_height, max_jump_distance))
		{
			return true;
		}
		lvl[row][column] = ' ';
	}

	return false;
}

bool player_hits_block(char** lvl, float player_x, float player_y, int cell_size, int hud_height,
	int player_height, int player_width, int height, int width)
{
	// Check several points along both sides so horizontal movement cannot enter a solid tile.
	float left_x = player_x + 1;
	float right_x = player_x + player_width - 1;
	float top_y = player_y + 1 - hud_height;
	// The player starts above the level area, so clamp this sample to its first row.
	if (top_y < 0) top_y = 0;
	float middle_y = player_y + player_height / 2 - hud_height;
	float bottom_y = player_y + player_height - 1 - hud_height;

	return is_block(left_x, top_y, cell_size, height, width, lvl) ||
		is_block(left_x, middle_y, cell_size, height, width, lvl) ||
		is_block(left_x, bottom_y, cell_size, height, width, lvl) ||
		is_block(right_x, top_y, cell_size, height, width, lvl) ||
		is_block(right_x, middle_y, cell_size, height, width, lvl) ||
		is_block(right_x, bottom_y, cell_size, height, width, lvl);
}

void display_level(RenderWindow& window, char** lvl, Texture& bgTex, Sprite& bgSprite,
	Texture& blockTexture, Sprite& blockSprite, Texture& steelTexture, Sprite& steelSprite,
	const int height, const int width, const int cell_size, const int hud_height, float camera_x)
{
	window.draw(bgSprite);

	for (int i = 0; i < height; i += 1)
	{
		for (int j = 0; j < width; j += 1)
		{
			if (lvl[i][j] == '#')
			{
				blockSprite.setPosition(j * cell_size - camera_x, i * cell_size + hud_height);
				window.draw(blockSprite);
			}
			else if (lvl[i][j] == 'S')
			{
				steelSprite.setPosition(j * cell_size - camera_x, i * cell_size + hud_height);
				window.draw(steelSprite);
			}
		}
	}
}

// Logic for player gravity and collision detection synced with hud_height.
void player_gravity(char** lvl, float& offset_y, float& velocityY, bool& onGround,
	const float& gravity, float& terminal_Velocity, float& player_x, float& player_y,
	const int cell_size, const int hud_height, int& Pheight, int& Pwidth,
	const int height, const int width)
{
	player_y += velocityY;
	bool vertical_collision = false;
	onGround = false;

	if (velocityY >= 0)
	{
		// While falling, snap the player's feet to the top of the tile they land on.
		float foot_grid_y = player_y + Pheight + 1 - hud_height;
		bool hit_floor =
			is_block(player_x + 5, foot_grid_y, cell_size, height, width, lvl) ||
			is_block(player_x + Pwidth / 2, foot_grid_y, cell_size, height, width, lvl) ||
			is_block(player_x + Pwidth - 5, foot_grid_y, cell_size, height, width, lvl);

		if (hit_floor)
		{
			int row = (int)foot_grid_y / cell_size;
			if (row >= 0 && row < height)
			{
				player_y = (float)(row * cell_size + hud_height - Pheight);
				velocityY = 0;
				onGround = true;
				vertical_collision = true;
			}
		}
	}
	else
	{
		// While jumping, stop the player's head at the underside of a solid tile.
		float head_grid_y = player_y - hud_height;
		bool hit_ceiling =
			is_block(player_x + 5, head_grid_y, cell_size, height, width, lvl) ||
			is_block(player_x + Pwidth / 2, head_grid_y, cell_size, height, width, lvl) ||
			is_block(player_x + Pwidth - 5, head_grid_y, cell_size, height, width, lvl);

		if (hit_ceiling)
		{
			if (head_grid_y < 0)
			{
				player_y = (float)hud_height;
				velocityY = 0;
				vertical_collision = true;
			}
			else
			{
				int row = (int)head_grid_y / cell_size;
				if (row < height)
				{
					player_y = (float)((row + 1) * cell_size + hud_height);
					velocityY = 0;
					vertical_collision = true;
				}
			}
		}
	}

	if (!vertical_collision)
	{
		velocityY += gravity;
		if (velocityY > terminal_Velocity) velocityY = terminal_Velocity;
	}

	offset_y = player_y;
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
	const int width = 36;
	const float level_pixel_width = static_cast<float>(width * cell_size);
	char** lvl;

	Font hudFont;
	if (!hudFont.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"))
	{
		cerr << "Failed to load the HUD font." << endl;
		return 1;
	}
// scoreboard showup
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
	Texture steelTexture;
	Sprite steelSprite;

	if (!bgTex.loadFromFile("Data/bg.jpeg"))
	{
		cerr << "Failed to load the background texture." << endl;
		return 1;
	}
	bgSprite.setTexture(bgTex);
	bgSprite.setPosition(0, 0);
	const int bg_texture_width = static_cast<int>(bgTex.getSize().x);
	const int bg_texture_height = static_cast<int>(bgTex.getSize().y);
	const float bg_scale_x = level_pixel_width / bg_texture_width;
	const int bg_view_width = static_cast<int>(screen_x / bg_scale_x);
	const int max_background_scroll = bg_texture_width - bg_view_width;
	bgSprite.setScale(
		bg_scale_x,
		static_cast<float>(screen_y) / bg_texture_height);
	bgSprite.setTextureRect(IntRect(0, 0, bg_view_width, bg_texture_height));

	blockTexture.loadFromFile("Data/block1.png");
	blockSprite.setTexture(blockTexture);

	if (!steelTexture.loadFromFile("Data/steel_block.png"))
	{
		steelTexture = blockTexture;
		steelSprite.setTexture(steelTexture);
		steelSprite.setColor(Color(150, 175, 205));
	}
	else
	{
		steelSprite.setTexture(steelTexture);
	}

	// Music initialisation
	Music lvlMusic;

	lvlMusic.openFromFile("Data/mus.ogg");
	lvlMusic.setVolume(20);
	lvlMusic.play();
	lvlMusic.setLoop(true);

	// player data
	float player_x = 780;
	float player_y = 60;
	float background_scroll_x = 0;
	float speed = 4.0f;          // Left/right walk speed
	float crouch_speed = 2.0f;   // Left/right crouch-run speed
	float jump_power = -14.0f;   // Upar jump karne ki speed
	const float gravity = 1;
// movin direction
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
// player texture load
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
			lvl[i][j] = ' ';
		}
	}

	for (int j = 0; j < width; j += 1)
	{
		lvl[height - 1][j] = '#';
	}

	int start_column = (int)player_x / cell_size;
	int start_row = height - 2;
	const int end_column = 1;
	const int minimum_platform_row = height - 4;
	const int maximum_platform_row = height - 2;
	float jump_height = -jump_power;
	if (jump_height < 0) jump_height = -jump_height;
	// Estimate the jump envelope from the same jump and gravity values used by player_gravity.
	float max_jump_height = jump_height * jump_height / (2 * gravity);
	float max_jump_distance = speed * (2 * jump_height / gravity);

	// Start beneath the player, then use backtracking to build a reachable route to the left.
	lvl[start_row][start_column] = 'S';
	if (!place_steel_route_backtracking(lvl, start_column - 1, start_row, end_column,
		minimum_platform_row, maximum_platform_row, cell_size, PlayerWidth,
		max_jump_height, max_jump_distance))
	{
		cerr << "Could not generate a reachable steel platform route." << endl;
		lvlMusic.stop();
		for (int i = 0; i < height; i++)
		{
			delete[] lvl[i];
		}
		delete[] lvl;
		return 1;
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

		// Keep the player's world position within the level boundaries.
		if (player_x < 0) player_x = 0;
		if (player_x > level_pixel_width - PlayerWidth)
			player_x = level_pixel_width - PlayerWidth;

		// Side block collision check synced with hud_height
		if (player_hits_block(lvl, player_x, player_y, cell_size, hud_height,
			PlayerHeight, PlayerWidth, height, width))
		{
			player_x = old_x;
		}

		float camera_x = max(0.0f, min(level_pixel_width - screen_x,
			player_x + PlayerWidth / 2.0f - screen_x / 2.0f));
		background_scroll_x = max(0.0f, min(static_cast<float>(max_background_scroll),
			camera_x / bg_scale_x));
		bgSprite.setTextureRect(IntRect(
			static_cast<int>(background_scroll_x), 0, bg_view_width, bg_texture_height));

		// Jumping logic
		bool want_jump = Keyboard::isKeyPressed(Keyboard::Space) ||
			Keyboard::isKeyPressed(Keyboard::W) ||
			Keyboard::isKeyPressed(Keyboard::Up);
		if (want_jump && onGround)
		{
			velocityY = jump_power;
			onGround = false;
		}

		window.clear();

		display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, steelTexture, steelSprite,
			height, width, cell_size, hud_height, camera_x);
		player_gravity(lvl, offset_y, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y, cell_size, hud_height, PlayerHeight, PlayerWidth, height, width);
		show_jump(onGround, frame_index);

		PlayerSprite.setTexture(spriteFrames[frame_index], true);
		float sprite_y = player_y + PlayerHeight - spriteFrames[frame_index].getSize().y * base_scale_y;
		// player facin and showup
		if (facing == -1)
		{
			PlayerSprite.setScale(-base_scale_x, base_scale_y);
			PlayerSprite.setPosition(player_x + PlayerWidth - camera_x, sprite_y);
		}
		else
		{
			PlayerSprite.setScale(base_scale_x, base_scale_y);
			PlayerSprite.setPosition(player_x - camera_x, sprite_y);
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
