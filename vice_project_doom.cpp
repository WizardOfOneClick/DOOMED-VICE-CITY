#include <iostream>
#include <fstream>
#include <string> // needed to turn the health number into text, done by fateh
#include <cmath>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>

using namespace sf;
using namespace std;

int screen_x = 1136;
int screen_y = 896;

// Most magnum bullets that can be on the screen at the same time, done by fateh
const int max_bullets = 10;

// The player only has 3 grenades so 3 slots are enough, done by fateh
const int max_grenades = 3;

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
			// Run cycle is hart_02..hart_05 (indexes 1-4); index 5 (hart_06) is the jump pose.
			if (frame_index > 4)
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
			// The sheet only has two crouch poses: hart_07 (index 6) and hart_09 (index 8).
			// hart_08 (index 7) is the skull icon, so alternate 6 <-> 8 and skip it.
			frame_index = (frame_index == 8) ? 6 : 8;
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

// Puts hand-made blocks ('#') and spikes ('^') into the level on the right side of the start, done by fateh
// Row 12 is the floor, so row 11 is the row you stand on, done by fateh
// Every step up is only 1 block high so the player can always jump onto it, done by fateh
void place_hardcoded_map(char** lvl)
{
	// First small staircase going up (columns 15 to 18), done by fateh
	lvl[11][15] = '#';
	lvl[11][16] = '#';
	lvl[10][16] = '#';
	lvl[11][17] = '#';
	lvl[10][17] = '#';
	lvl[11][18] = '#';

	// Single spikes on the floor, the player has to jump over them, done by fateh
	lvl[11][21] = '^';
	lvl[11][24] = '^';
	lvl[11][27] = '^';

	// Second staircase going higher (columns 29 to 32), done by fateh
	lvl[11][29] = '#';
	lvl[11][30] = '#';
	lvl[10][30] = '#';
	lvl[11][31] = '#';
	lvl[10][31] = '#';
	lvl[9][31] = '#';
	lvl[11][32] = '#';
	lvl[10][32] = '#';
	lvl[9][32] = '#';

	// Spike on top of the high platform, done by fateh
	lvl[8][32] = '^';

	// Last spike on the floor after the drop, done by fateh
	lvl[11][34] = '^';
}

// Returns true if the player is touching any spike, done by fateh
// The hitboxes are made a bit smaller than the pictures so it feels fair, done by fateh
bool player_touches_spike(char** lvl, float player_x, float player_y, int cell_size, int hud_height,
	int player_height, int player_width, int height, int width)
{
	// Smaller player box, done by fateh
	float p_left = player_x + 10;
	float p_right = player_x + player_width - 10;
	float p_top = player_y + 10;
	float p_bottom = player_y + player_height;

	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			if (lvl[i][j] == '^')
			{
				// Spike box is only the middle and lower part of its cell, done by fateh
				float s_left = j * cell_size + 16;
				float s_right = j * cell_size + 48;
				float s_top = i * cell_size + hud_height + 40;
				float s_bottom = i * cell_size + hud_height + cell_size;

				// Two boxes overlap when none of them is fully left, right, above or below the other, done by fateh
				if (p_right > s_left && p_left < s_right && p_bottom > s_top && p_top < s_bottom)
				{
					return true;
				}
			}
		}
	}
	return false;
}

// Draws every spike using the spike picture, done by fateh
void display_spikes(RenderWindow& window, char** lvl, Sprite& spikeSprite,
	const int height, const int width, const int cell_size, const int hud_height, float camera_x)
{
	for (int i = 0; i < height; i++)
	{
		for (int j = 0; j < width; j++)
		{
			if (lvl[i][j] == '^')
			{
				spikeSprite.setPosition(j * cell_size - camera_x, i * cell_size + hud_height);
				window.draw(spikeSprite);
			}
		}
	}
}

// Puts a new magnum bullet in the first free slot of the bullet arrays, done by fateh
void spawn_bullet(float bulletX[], float bulletY[], int bulletDir[], bool bulletActive[], float x, float y, int dir)
{
	for (int i = 0; i < max_bullets; i++)
	{
		if (bulletActive[i] == false)
		{
			bulletX[i] = x;
			bulletY[i] = y;
			bulletDir[i] = dir;
			bulletActive[i] = true;
			return;
		}
	}
}

// Moves every bullet and removes the ones that hit a block or leave the screen, done by fateh
void update_bullets(char** lvl, float bulletX[], float bulletY[], int bulletDir[], bool bulletActive[],
	float bullet_speed, Texture& bulletTex, int cell_size, int hud_height, int height, int width, float camera_x)
{
	float bullet_w = (float)bulletTex.getSize().x;
	float bullet_h = (float)bulletTex.getSize().y;

	for (int i = 0; i < max_bullets; i++)
	{
		if (bulletActive[i] == true)
		{
			bulletX[i] = bulletX[i] + bulletDir[i] * bullet_speed;

			// The front of the bullet is the right side when going right and the left side when going left, done by fateh
			float front_x = bulletX[i];
			if (bulletDir[i] == 1)
			{
				front_x = bulletX[i] + bullet_w;
			}

			// is_block wants a y without the hud, so the hud height is taken away, done by fateh
			if (is_block(front_x, bulletY[i] + bullet_h / 2 - hud_height, cell_size, height, width, lvl))
			{
				bulletActive[i] = false;
			}

			// Remove the bullet when it is far outside the visible part of the level, done by fateh
			if (bulletX[i] < camera_x - 50 || bulletX[i] > camera_x + screen_x + 50)
			{
				bulletActive[i] = false;
			}
		}
	}
}

// Draws all active bullets, flipping the picture when the bullet goes left, done by fateh
void draw_bullets(RenderWindow& window, Sprite& bulletSprite, Texture& bulletTex, float bulletX[], float bulletY[],
	int bulletDir[], bool bulletActive[], float camera_x)
{
	for (int i = 0; i < max_bullets; i++)
	{
		if (bulletActive[i] == true)
		{
			if (bulletDir[i] == 1)
			{
				bulletSprite.setScale(1, 1);
				bulletSprite.setPosition(bulletX[i] - camera_x, bulletY[i]);
			}
			else
			{
				bulletSprite.setScale(-1, 1);
				bulletSprite.setPosition(bulletX[i] + bulletTex.getSize().x - camera_x, bulletY[i]);
			}
			window.draw(bulletSprite);
		}
	}
}

// Grenade states: 0 = slot is free, 1 = flying through the air, 2 = exploding, done by fateh
// Starts a grenade in a free slot, returns true if one was thrown, done by fateh
bool spawn_grenade(float grenadeX[], float grenadeY[], float grenadeVX[], float grenadeVY[], int grenadeState[],
	int grenadeTimer[], float x, float y, int dir)
{
	for (int i = 0; i < max_grenades; i++)
	{
		if (grenadeState[i] == 0)
		{
			grenadeX[i] = x;
			grenadeY[i] = y;
			grenadeVX[i] = 7.0f * dir;   // thrown forward, done by fateh
			grenadeVY[i] = -8.0f;        // and a little bit up, done by fateh
			grenadeState[i] = 1;
			grenadeTimer[i] = 90;        // explodes by itself after 90 frames (1.5 seconds), done by fateh
			return true;
		}
	}
	return false;
}

// Moves the grenades with gravity and explodes them on a block or when the fuse ends, done by fateh
void update_grenades(char** lvl, float grenadeX[], float grenadeY[], float grenadeVX[], float grenadeVY[],
	int grenadeState[], int grenadeTimer[], int cell_size, int hud_height, int height, int width)
{
	for (int i = 0; i < max_grenades; i++)
	{
		if (grenadeState[i] == 1)
		{
			grenadeVY[i] = grenadeVY[i] + 0.5f;
			grenadeX[i] = grenadeX[i] + grenadeVX[i];
			grenadeY[i] = grenadeY[i] + grenadeVY[i];
			grenadeTimer[i]--;

			// Grenade is 16 x 16 so its middle is 8 pixels from the corner, done by fateh
			bool hit_block = is_block(grenadeX[i] + 8, grenadeY[i] + 8 - hud_height, cell_size, height, width, lvl);

			if (hit_block || grenadeTimer[i] <= 0)
			{
				grenadeState[i] = 2;
				grenadeTimer[i] = 20;   // the explosion picture stays for 20 frames, done by fateh
			}
		}
		else if (grenadeState[i] == 2)
		{
			grenadeTimer[i]--;
			if (grenadeTimer[i] <= 0)
			{
				grenadeState[i] = 0;
			}
		}
	}
}

// Draws flying grenades and explosions, done by fateh
void draw_grenades(RenderWindow& window, Sprite& grenadeSprite, Sprite& explosionSprite, Texture& explosionTex,
	float grenadeX[], float grenadeY[], int grenadeState[], float camera_x)
{
	for (int i = 0; i < max_grenades; i++)
	{
		if (grenadeState[i] == 1)
		{
			grenadeSprite.setPosition(grenadeX[i] - camera_x, grenadeY[i]);
			window.draw(grenadeSprite);
		}
		else if (grenadeState[i] == 2)
		{
			// Explosion picture is centered on the grenade, done by fateh
			float half_w = explosionTex.getSize().x / 2.0f;
			float half_h = explosionTex.getSize().y / 2.0f;
			explosionSprite.setPosition(grenadeX[i] + 8 - half_w - camera_x, grenadeY[i] + 8 - half_h);
			window.draw(explosionSprite);
		}
	}
}

// Logic for player gravity and collision detection synced with hud_height.
void player_gravity(char** lvl, float& velocityY, bool& onGround,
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

	// Try a few common font locations (Linux, macOS, Windows) so the HUD font works on more machines.
	Font hudFont;
	const char* fontPaths[] = {
		"/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
		"/usr/share/fonts/dejavu/DejaVuSansMono.ttf",
		"/System/Library/Fonts/Menlo.ttc",
		"C:/Windows/Fonts/consola.ttf"
	};
	bool fontLoaded = false;
	for (int i = 0; i < 4 && !fontLoaded; i++)
	{
		fontLoaded = hudFont.loadFromFile(fontPaths[i]);
	}
	if (!fontLoaded)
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

	// Separate text that shows the health number next to the word HEALTH, done by fateh
	Text healthText;
	healthText.setFont(hudFont);
	healthText.setCharacterSize(22);
	healthText.setFillColor(Color::White);
	healthText.setPosition(130, 16);

	// Spike picture, done by fateh
	Texture spikeTexture;
	Sprite spikeSprite;
	if (!spikeTexture.loadFromFile("Data/spike.png"))
	{
		cerr << "Failed to load Data/spike.png." << endl;
		return 1;
	}
	spikeSprite.setTexture(spikeTexture);

	// Weapon pictures, done by fateh
	// Hud slot 0 is the .44 magnum, slot 1 is the whip and slot 2 is the grenades
	Texture iconTex[3];
	Sprite iconSprite[3];
	const char* iconFiles[3] = { "Data/icon_magnum.png", "Data/icon_whip.png", "Data/icon_grenade.png" };

	for (int i = 0; i < 3; i++)
	{
		if (!iconTex[i].loadFromFile(iconFiles[i]))
		{
			cerr << "Failed to load " << iconFiles[i] << "." << endl;
			return 1;
		}
		iconSprite[i].setTexture(iconTex[i]);
		// The three weapon slots sit side by side on the right of the hud, done by fateh
		iconSprite[i].setPosition(590 + i * 180, 16);
	}

	// Text next to each weapon icon showing its key and its ammo, done by fateh
	Text weaponText[3];
	for (int i = 0; i < 3; i++)
	{
		weaponText[i].setFont(hudFont);
		weaponText[i].setCharacterSize(22);
		weaponText[i].setFillColor(Color::White);
		weaponText[i].setPosition(590 + i * 180 + 72, 18);
	}

	// Magnum bullet picture, done by fateh
	Texture bulletTex;
	Sprite bulletSprite;
	if (!bulletTex.loadFromFile("Data/bullet_magnum.png"))
	{
		cerr << "Failed to load Data/bullet_magnum.png." << endl;
		return 1;
	}
	bulletSprite.setTexture(bulletTex);

	// Grenade and explosion pictures, done by fateh
	Texture grenadeTex;
	Sprite grenadeSprite;
	Texture explosionTex;
	Sprite explosionSprite;
	if (!grenadeTex.loadFromFile("Data/grenade.png"))
	{
		cerr << "Failed to load Data/grenade.png." << endl;
		return 1;
	}
	if (!explosionTex.loadFromFile("Data/explosion.png"))
	{
		cerr << "Failed to load Data/explosion.png." << endl;
		return 1;
	}
	grenadeSprite.setTexture(grenadeTex);
	explosionSprite.setTexture(explosionTex);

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

	if (!blockTexture.loadFromFile("Data/block1.png"))
	{
		cerr << "Failed to load Data/block1.png." << endl;
		return 1;
	}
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

	if (!lvlMusic.openFromFile("Data/mus.ogg"))
	{
		cerr << "Failed to load Data/mus.ogg." << endl;
		return 1;
	}
	lvlMusic.setVolume(20);
	lvlMusic.setLoop(true);
	lvlMusic.play();

	// player data
	float player_x = 780;
	float player_y = 60;
	float background_scroll_x = 0;
	float speed = 4.0f;          // Left/right walk speed
	float crouch_speed = 2.0f;   // Left/right crouch-run speed
	float jump_power = -14.0f;   // Upar jump karne ki speed
	const float gravity = 1;
	// Player health, starts at 10 hp, done by fateh
	int health = 10;

	// Frames left before the player can be hurt again, stops losing all health in one touch, done by fateh
	int damage_cooldown = 0;

	// Weapon data, done by fateh
	int current_weapon = 0;        // 0 = .44 magnum, 1 = whip, switched with Q, done by fateh
	int magnum_ammo = 15;          // the magnum only has 15 bullets, done by fateh
	int grenades_left = 3;         // only 3 grenades, thrown with G, done by fateh
	float bullet_speed = 14;       // pixels the magnum bullet moves every frame, done by fateh
	int shoot_cooldown = 0;        // frames to wait before the next shot or whip swing, done by fateh
	int whip_timer = 0;            // frames left of the whip swing, 0 means the whip is not out, done by fateh

	// The whip uses the attack pictures that are already in the sprite set, done by fateh
	// Standing whip = hart_14 to hart_18 (index 13 to 17), crouching whip = hart_36 to hart_40 (index 35 to 39), done by fateh
	const int whip_picture_count = 5;    // one swing is made of 5 pictures, done by fateh
	const int whip_picture_delay = 4;    // every picture stays for 4 frames, done by fateh
	const int whip_total_frames = 20;    // 5 pictures x 4 frames = 20 frames for one swing, done by fateh
	int whip_dir = 1;                    // direction the player was facing when the swing started, done by fateh
	int whip_crouching = 0;              // 1 if the swing started while crouching, done by fateh

	// The whip pictures have different widths, so each one is moved to keep the body in the same place, done by fateh
	// Number of picture pixels to the left of the body (the whip is behind the body in those pictures), done by fateh
	int stand_whip_body_x[5] = { 0, 15, 11, 0, 0 };
	int crouch_whip_body_x[5] = { 0, 15, 5, 0, 0 };
	// Number of picture pixels below the feet (only the last crouch picture has a whip tip below the feet), done by fateh
	int crouch_whip_body_y[5] = { 0, 0, 0, 0, 4 };

	// The keys Q and G only count once per press, so the old state of the key is remembered, done by fateh
	bool q_was_down = false;
	bool g_was_down = false;

	// Magnum bullet arrays, one slot per bullet, done by fateh
	float bulletX[max_bullets];
	float bulletY[max_bullets];
	int bulletDir[max_bullets];
	bool bulletActive[max_bullets];
	for (int i = 0; i < max_bullets; i++)
	{
		bulletX[i] = 0;
		bulletY[i] = 0;
		bulletDir[i] = 1;
		bulletActive[i] = false;
	}

	// Grenade arrays, one slot per grenade, done by fateh
	float grenadeX[max_grenades];
	float grenadeY[max_grenades];
	float grenadeVX[max_grenades];
	float grenadeVY[max_grenades];
	int grenadeState[max_grenades];
	int grenadeTimer[max_grenades];
	for (int i = 0; i < max_grenades; i++)
	{
		grenadeX[i] = 0;
		grenadeY[i] = 0;
		grenadeVX[i] = 0;
		grenadeVY[i] = 0;
		grenadeState[i] = 0;
		grenadeTimer[i] = 0;
	}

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

	float velocityY = 0;

	float terminal_Velocity = 20;

	int PlayerHeight = 96;
	int PlayerWidth = 54;
// player texture load
	if (!PlayerTexture.loadFromFile("Data/player.png"))
	{
		cerr << "Failed to load Data/player.png." << endl;
		return 1;
	}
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

	// Add the hand-made blocks and spikes after the route is built, done by fateh
	place_hardcoded_map(lvl);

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
		// Space is now used for shooting so jumping only uses W and Up, done by fateh
		bool want_jump = Keyboard::isKeyPressed(Keyboard::W) ||
			Keyboard::isKeyPressed(Keyboard::Up);
		if (want_jump && onGround)
		{
			velocityY = jump_power;
			onGround = false;
		}

		window.clear();

		display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, steelTexture, steelSprite,
			height, width, cell_size, hud_height, camera_x);
		// Draw spikes on top of the level, done by fateh
		display_spikes(window, lvl, spikeSprite, height, width, cell_size, hud_height, camera_x);
		player_gravity(lvl, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y, cell_size, hud_height, PlayerHeight, PlayerWidth, height, width);
		show_jump(onGround, frame_index);

		// Count down the hurt timer, done by fateh
		if (damage_cooldown > 0)
		{
			damage_cooldown--;
		}

		// Touching a spike takes 1 health, then there are 60 frames (1 second) of safety, done by fateh
		if (damage_cooldown == 0 && health > 0 &&
			player_touches_spike(lvl, player_x, player_y, cell_size, hud_height, PlayerHeight, PlayerWidth, height, width))
		{
			health = health - 1;
			damage_cooldown = 60;
		}

		// Q switches between the magnum and the whip, it counts only once per press, done by fateh
		bool q_down = Keyboard::isKeyPressed(Keyboard::Q);
		if (q_down && !q_was_down)
		{
			if (current_weapon == 0)
			{
				current_weapon = 1;
			}
			else if (magnum_ammo > 0)
			{
				current_weapon = 0;
			}
		}
		q_was_down = q_down;

		// Count down the time between shots and the whip swing, done by fateh
		if (shoot_cooldown > 0)
		{
			shoot_cooldown--;
		}
		if (whip_timer > 0)
		{
			whip_timer--;
		}

		// Space uses the chosen weapon: the magnum shoots a bullet, the whip swings, done by fateh
		if (Keyboard::isKeyPressed(Keyboard::Space) && shoot_cooldown == 0 && health > 0)
		{
			if (current_weapon == 0 && magnum_ammo > 0)
			{
				float bullet_h = (float)bulletTex.getSize().y;

				// The gun is lower down when the player is crouching, done by fateh
				float gun_y = player_y + 34;
				if (crouch_held == 1)
				{
					gun_y = player_y + 60;
				}

				// Bullet starts just in front of the player, done by fateh
				float gun_x = player_x + PlayerWidth;
				if (facing == -1)
				{
					gun_x = player_x - bulletTex.getSize().x;
				}

				spawn_bullet(bulletX, bulletY, bulletDir, bulletActive, gun_x, gun_y - bullet_h / 2, facing);
				magnum_ammo = magnum_ammo - 1;
				shoot_cooldown = 25;

				// When the magnum is empty go to the whip, done by fateh
				if (magnum_ammo == 0)
				{
					current_weapon = 1;
				}
			}
			else if (current_weapon == 1 && whip_timer == 0)
			{
				// Remember the direction and if the player is crouching, they stay the same for the whole swing, done by fateh
				whip_timer = whip_total_frames;
				whip_dir = facing;
				whip_crouching = crouch_held;
				shoot_cooldown = 25;
			}
		}

		// G throws a grenade, it counts only once per press, done by fateh
		bool g_down = Keyboard::isKeyPressed(Keyboard::G);
		if (g_down && !g_was_down && grenades_left > 0 && health > 0)
		{
			float throw_y = player_y + 20;
			if (crouch_held == 1)
			{
				throw_y = player_y + 50;
			}
			float throw_x = player_x + PlayerWidth / 2 - 8 + facing * 20;

			if (spawn_grenade(grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer, throw_x, throw_y, facing))
			{
				grenades_left = grenades_left - 1;
			}
		}
		g_was_down = g_down;

		// Move the bullets and the grenades, done by fateh
		update_bullets(lvl, bulletX, bulletY, bulletDir, bulletActive, bullet_speed, bulletTex,
			cell_size, hud_height, height, width, camera_x);
		update_grenades(lvl, grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer,
			cell_size, hud_height, height, width);

		// Normally the walking, standing or jumping picture is drawn, done by fateh
		int draw_index = frame_index;
		int draw_dir = facing;
		int body_x = 0;   // picture pixels left of the body, done by fateh
		int body_y = 0;   // picture pixels below the feet, done by fateh

		// While the whip swings, the whip pictures from the sprite set are drawn instead, done by fateh
		if (whip_timer > 0)
		{
			// Which of the 5 whip pictures to show right now (0 to 4), done by fateh
			int whip_step = (whip_total_frames - whip_timer) / whip_picture_delay;
			if (whip_step > whip_picture_count - 1)
			{
				whip_step = whip_picture_count - 1;
			}

			draw_dir = whip_dir;
			if (whip_crouching == 1)
			{
				// Crouching whip, done by fateh
				draw_index = 35 + whip_step;
				body_x = crouch_whip_body_x[whip_step];
				body_y = crouch_whip_body_y[whip_step];
			}
			else
			{
				// Standing or running whip, done by fateh
				draw_index = 13 + whip_step;
				body_x = stand_whip_body_x[whip_step];
			}
		}

		PlayerSprite.setTexture(spriteFrames[draw_index], true);
		// The feet of the picture sit on the bottom of the player box, done by fateh
		float sprite_y = player_y + PlayerHeight - ((int)spriteFrames[draw_index].getSize().y - body_y) * base_scale_y;
		// player facin and showup
		if (draw_dir == -1)
		{
			// Mirrored picture grows to the left, so it is moved right by the part that sticks out, done by fateh
			PlayerSprite.setScale(-base_scale_x, base_scale_y);
			PlayerSprite.setPosition(player_x + PlayerWidth + body_x * base_scale_x - camera_x, sprite_y);
		}
		else
		{
			PlayerSprite.setScale(base_scale_x, base_scale_y);
			PlayerSprite.setPosition(player_x - body_x * base_scale_x - camera_x, sprite_y);
		}
		window.draw(PlayerSprite);

		// Draw the bullets and grenades after the player, done by fateh
		draw_bullets(window, bulletSprite, bulletTex, bulletX, bulletY, bulletDir, bulletActive, camera_x);
		draw_grenades(window, grenadeSprite, explosionSprite, explosionTex, grenadeX, grenadeY, grenadeState, camera_x);


		window.draw(scoreboard);

		// Update the health number on the HUD and draw it, done by fateh
		healthText.setString(to_string(health));
		window.draw(healthText);

		// Draw the weapon icons and their ammo in the hud, the weapon in your hand is yellow, done by fateh
		weaponText[0].setString("Q:" + to_string(magnum_ammo));
		weaponText[1].setString("Q:INF");
		weaponText[2].setString("G:" + to_string(grenades_left));
		for (int i = 0; i < 3; i++)
		{
			if (i == current_weapon)
			{
				weaponText[i].setFillColor(Color::Yellow);
			}
			else
			{
				weaponText[i].setFillColor(Color::White);
			}

			window.draw(iconSprite[i]);
			window.draw(weaponText[i]);
		}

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