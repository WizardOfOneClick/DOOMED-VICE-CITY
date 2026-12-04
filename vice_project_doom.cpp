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

// Most magnum bullets that can be on the screen at the same time, done by fateh
const int max_bullets = 10;

// The player only has 3 grenades so 3 slots are enough, done by fateh
const int max_grenades = 3;
const int temporary_block_lifetime = 30;
const int max_jump_warriors = 5;

bool rectangles_overlap(float x1, float y1, float w1, float h1,
	float x2, float y2, float w2, float h2);

void int_to_chars(int value, char* output)
{
	bool negative = value < 0;
	unsigned int magnitude = static_cast<unsigned int>(value);
	if (negative)
	{
		magnitude = 0u - magnitude;
	}

	char reversed_digits[sizeof(int) * 3 + 1];
	int digit_count = 0;
	do
	{
		reversed_digits[digit_count++] = static_cast<char>('0' + magnitude % 10);
		magnitude /= 10;
	} while (magnitude > 0);

	int output_index = 0;
	if (negative)
	{
		output[output_index++] = '-';
	}
	while (digit_count > 0)
	{
		output[output_index++] = reversed_digits[--digit_count];
	}
	output[output_index] = '\0';
}

void decrement_game_timer(int& seconds_left, int& frame_counter)
{
	if (seconds_left <= 0) return;

	frame_counter++;
	if (frame_counter >= 60)
	{
		frame_counter = 0;
		seconds_left--;
	}
}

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
			frame_index = 9;
			frame_tick = 0;
		}
		break;

	case 1:
		facing = 1;
		player_x += crouch_speed;
		if (anim_state != 3)
		{
			anim_state = 3;
			frame_index = 9;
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
			// Crouch movement uses the somersault sequence hart_10..hart_13 (indexes 9..12).
			frame_index++;
			if (frame_index > 12)
			{
				frame_index = 9;
			}
		}
		break;

	case 2:
		frame_index = 8;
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

int get_sprite_feet_y(int draw_index)
{
	switch (draw_index)
	{
	case 35:
		return 21;
	case 36:
	case 45:
	case 56:
	case 57:
	case 58:
	case 59:
	case 46:
	case 47:
	case 48:
	case 49:
		return 27;
	case 9:
		return 27;
	case 10:
	case 11:
	case 12:
	case 37:
		return 28;
	case 38:
		return 31;
	case 39:
	case 44:
	case 55:
	default:
		return 32;
	}
}

// Checks for solid tiles ('#' = block, 'S' = steel block) using grid coordinates (x, y relative to level area).
bool is_block(float x, float y, int cell_size, int height, int width, char** lvl)
{
	if (x < 0 || y < 0) return true;

	int col = (int)x / cell_size;
	int row = (int)y / cell_size;
	if (row < 0 || row >= height || col < 0 || col >= width) return false;

	return (lvl[row][col] == '#' || lvl[row][col] == 'S' ||
		lvl[row][col] == 'T' || lvl[row][col] == 'C');
}

void update_crumbling_blocks(char** lvl, int timers[], bool on_ground, float player_x,
	float player_y, int player_width, int player_height, int cell_size, int hud_height,
	int height, int width)
{
	for (int row = 0; row < height; row++)
	{
		for (int col = 0; col < width; col++)
		{
			int timer_index = row * width + col;
			if (lvl[row][col] == 'C' && timers[timer_index] > 0)
			{
				timers[timer_index]--;
				if (timers[timer_index] == 0)
				{
					lvl[row][col] = ' ';
				}
			}
		}
	}

	if (!on_ground) return;

	float foot_y = player_y + player_height + 1 - hud_height;
	if (foot_y < 0) return;
	int row = static_cast<int>(foot_y) / cell_size;
	if (row < 0 || row >= height) return;

	float foot_x[3] = {
		player_x + 5,
		player_x + player_width / 2.0f,
		player_x + player_width - 5
	};
	for (int i = 0; i < 3; i++)
	{
		if (foot_x[i] < 0) continue;
		int col = static_cast<int>(foot_x[i]) / cell_size;
		if (col >= 0 && col < width && lvl[row][col] == 'T')
		{
			int timer_index = row * width + col;
			lvl[row][col] = 'C';
			timers[timer_index] = temporary_block_lifetime;
		}
	}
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
	Sprite& crumblingSprite,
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
			else if (lvl[i][j] == 'T')
			{
				crumblingSprite.setPosition(j * cell_size - camera_x, i * cell_size + hud_height);
				window.draw(crumblingSprite);
			}
			else if (lvl[i][j] == 'C')
			{
				crumblingSprite.setPosition(j * cell_size - camera_x, i * cell_size + hud_height);
				window.draw(crumblingSprite);
			}
		}
	}
}

// Adds a broken-up lower route; the gaps let the player fall through.
void place_hardcoded_map(char** lvl)
{
	for (int col = 0; col < 107; col++) lvl[11][col] = 'S';

	// Single-block gaps and cracked sections on the lowest route.
	lvl[11][5] = ' ';
	lvl[11][12] = ' ';
	lvl[11][19] = ' ';
	lvl[11][27] = ' ';
	lvl[11][35] = ' ';
	lvl[11][44] = ' ';
	lvl[11][54] = ' ';
	lvl[11][65] = ' ';
	lvl[11][75] = ' ';
	lvl[11][83] = ' ';
	lvl[11][101] = ' ';

	lvl[11][8] = 'T';
	lvl[11][22] = 'T';
	lvl[11][32] = 'T';
	lvl[11][41] = 'T';
	lvl[11][49] = 'T';
	lvl[11][59] = 'T';
	lvl[11][70] = 'T';
	lvl[11][79] = 'T';
	lvl[11][89] = 'T';
	lvl[11][97] = 'T';

	// A short stepped route on the left side.
	lvl[11][10] = 'S';
	lvl[11][11] = 'S';
	lvl[10][8] = 'S';
	lvl[10][9] = 'S';
	lvl[9][6] = 'S';
	lvl[9][7] = 'S';
	lvl[10][4] = 'S';
	lvl[10][5] = 'S';
	lvl[11][2] = 'S';
	lvl[11][3] = 'S';

	// First staircase to the right of the start.
	lvl[11][14] = 'S';
	lvl[11][15] = 'S';
	lvl[11][16] = 'S';
	lvl[10][15] = 'S';
	lvl[10][16] = 'S';

	// Higher staircase in the second frame.
	lvl[11][29] = 'S';
	lvl[11][30] = 'S';
	lvl[10][30] = 'S';
	lvl[11][31] = 'S';
	lvl[10][31] = 'S';
	lvl[9][31] = 'T';
	lvl[11][32] = 'S';
	lvl[10][32] = 'S';
	lvl[9][32] = 'T';

	// Hand-placed platform steps in frames three through six.
	lvl[11][39] = 'S';
	lvl[11][40] = 'S';
	lvl[10][41] = 'S';
	lvl[10][42] = 'S';
	lvl[9][43] = 'T';
	lvl[9][44] = 'T';
	lvl[10][45] = 'S';
	lvl[10][46] = 'S';

	lvl[11][57] = 'S';
	lvl[11][58] = 'S';
	lvl[10][59] = 'S';
	lvl[10][60] = 'S';
	lvl[9][61] = 'T';
	lvl[9][62] = 'T';
	lvl[10][63] = 'S';
	lvl[10][64] = 'S';

	lvl[10][77] = 'S';
	lvl[10][78] = 'S';
	lvl[9][79] = 'T';
	lvl[9][80] = 'T';
	lvl[10][81] = 'S';
	lvl[10][82] = 'S';

	lvl[11][93] = 'S';
	lvl[11][94] = 'S';
	lvl[10][95] = 'S';
	lvl[10][96] = 'S';
	lvl[9][97] = 'T';
	lvl[9][98] = 'T';
	lvl[10][99] = 'S';
	lvl[10][100] = 'S';
}

void reset_level_map(char** lvl, int timers[], int height, int width)
{
	for (int row = 0; row < height; row++)
	{
		for (int col = 0; col < width; col++)
		{
			lvl[row][col] = ' ';
			timers[row * width + col] = 0;
		}
	}
	place_hardcoded_map(lvl);
}


bool respawn_actor_on_previous_block(char** lvl, float& actor_x, float& actor_y,
	float& velocity_y, bool& on_ground, int actor_health, int actor_width,
	int actor_height, int cell_size, int hud_height, int height, int width,
	float last_safe_x, bool has_last_safe_position)
{
	if (actor_health <= 0 || actor_y + actor_height < screen_y)
	{
		return false;
	}

	for (int location = 0; location < 2; location++)
	{
		if (location == 1 && (!has_last_safe_position || last_safe_x == actor_x))
		{
			continue;
		}

		float candidate_x = location == 0 ? actor_x : last_safe_x;
		float foot_x[3] = {
			candidate_x + 5,
			candidate_x + actor_width / 2.0f,
			candidate_x + actor_width - 5
		};

		// The bottom row is intentionally empty; search upward from the row before it.
		for (int row = height - 2; row >= 0; row--)
		{
			for (int i = 0; i < 3; i++)
			{
				int col = static_cast<int>(foot_x[i]) / cell_size;
				if (col >= 0 && col < width &&
					is_block(foot_x[i], static_cast<float>(row * cell_size),
						cell_size, height, width, lvl))
				{
					actor_x = candidate_x;
					actor_y = static_cast<float>(row * cell_size + hud_height - actor_height);
					velocity_y = 0;
					on_ground = true;
					return true;
				}
			}
		}
	}

	return false;
}

// Puts a new magnum bullet in the first free slot of the bullet arrays, done by fateh
void spawn_bullet(float bulletX[], float bulletY[], float bulletStartX[], int bulletDir[], bool bulletActive[], float x, float y, int dir)
{
	for (int i = 0; i < max_bullets; i++)
	{
		if (bulletActive[i] == false)
		{
			bulletX[i] = x;
			bulletY[i] = y;
			bulletStartX[i] = x;
			bulletDir[i] = dir;
			bulletActive[i] = true;
			return;
		}
	}

}

// Moves every bullet and removes the ones that hit a block or leave the screen, done by fateh
void update_bullets(char** lvl, float bulletX[], float bulletY[], float bulletStartX[], int bulletDir[], bool bulletActive[],
	float bullet_speed, Texture& bulletTex, bool warriorActive[], int warriorHealth[],
	float warriorX[], float warriorY[], int warrior_damage,
	int cell_size, int hud_height, int height, int width, float camera_x)
{
	float bullet_w = (float)bulletTex.getSize().x;
	float bullet_h = (float)bulletTex.getSize().y;
	const float max_bullet_range = 5.0f * cell_size;

	for (int i = 0; i < max_bullets; i++)
	{
		if (bulletActive[i] == true)
		{
			bulletX[i] = bulletX[i] + bulletDir[i] * bullet_speed;

			for (int enemy = 0; enemy < max_jump_warriors; enemy++)
			{
				float warrior_left = warriorX[enemy] - 21.0f;
				if (warriorActive[enemy] &&
					rectangles_overlap(bulletX[i], bulletY[i], bullet_w, bullet_h,
						warrior_left, warriorY[enemy], 96.0f, 96.0f))
				{
					warriorHealth[enemy] -= warrior_damage;
					if (warriorHealth[enemy] <= 0)
					{
						warriorHealth[enemy] = 0;
						warriorActive[enemy] = false;
					}
					bulletActive[i] = false;
					break;
				}
			}

			if (!bulletActive[i]) continue;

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

			// Magnum bullets travel no farther than five steel-block widths.
			float bullet_distance = bulletX[i] - bulletStartX[i];
			if (bullet_distance < 0) bullet_distance = -bullet_distance;
			if (bullet_distance >= max_bullet_range)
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
	int grenadeState[], int grenadeTimer[], bool warriorActive[], int warriorHealth[],
	float warriorX[], float warriorY[], Texture& explosionTex, int grenade_damage,
	int cell_size, int hud_height, int height, int width)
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
				float explosion_width = static_cast<float>(explosionTex.getSize().x);
				float explosion_height = static_cast<float>(explosionTex.getSize().y);
				float explosion_left = grenadeX[i] + 8 - explosion_width / 2.0f;
				float explosion_top = grenadeY[i] + 8 - explosion_height / 2.0f;
				int remaining_damage = grenade_damage;

				for (int enemy = 0; enemy < max_jump_warriors && remaining_damage > 0; enemy++)
				{
					float warrior_left = warriorX[enemy] - 21.0f;
					if (warriorActive[enemy] &&
						rectangles_overlap(explosion_left, explosion_top,
							explosion_width, explosion_height,
							warrior_left, warriorY[enemy], 96.0f, 96.0f))
					{
						int damage = warriorHealth[enemy] < remaining_damage
							? warriorHealth[enemy]
							: remaining_damage;
						warriorHealth[enemy] -= damage;
						remaining_damage -= damage;
						if (warriorHealth[enemy] <= 0)
						{
							warriorHealth[enemy] = 0;
							warriorActive[enemy] = false;
						}
					}
				}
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

bool rectangles_overlap(float x1, float y1, float w1, float h1,
	float x2, float y2, float w2, float h2)
{
	return x1 < x2 + w2 &&
		x1 + w1 > x2 &&
		y1 < y2 + h2 &&
		y1 + h1 > y2;
}

void update_jump_warriors(char** lvl, int timers[], int spawn_frame[],
	bool spawned[], bool active[], int enemy_health[], bool on_ground[], float x[], float y[], float velocity_y[],
	int jump_timer[], int facing[], int anim_frame[], int& damage_cooldown,
	int& health, float player_x, float player_y,
	const int player_width, const int player_height,
	int current_frame, const int cell_size, const int hud_height,
	const int height, const int width)
{
	for (int i = 0; i < max_jump_warriors; i++)
	{
		if (!spawned[i] && spawn_frame[i] == current_frame)
		{
			spawned[i] = true;
			active[i] = true;
			enemy_health[i] = 10;
			jump_timer[i] = i * 8;
		}

		if (!active[i]) continue;

		if (jump_timer[i] > 0)
		{
			jump_timer[i]--;
		}

		facing[i] = x[i] < player_x ? 1 : -1;

		if (on_ground[i] && jump_timer[i] == 0)
		{
			velocity_y[i] = -16;
			on_ground[i] = false;
			jump_timer[i] = 45;
			anim_frame[i] = 1;
		}

		if (!on_ground[i])
		{
			x[i] += facing[i] * 2.0f;
		}

		y[i] += velocity_y[i];
		bool vertical_collision = false;
		on_ground[i] = false;

		if (velocity_y[i] >= 0)
		{
			float foot_y = y[i] + 96.0f + 1 - hud_height;
			bool hit_floor =
				is_block(x[i] + 5, foot_y, cell_size, height, width, lvl) ||
				is_block(x[i] + 27, foot_y, cell_size, height, width, lvl) ||
				is_block(x[i] + 49, foot_y, cell_size, height, width, lvl);

			if (hit_floor)
			{
				int row = static_cast<int>(foot_y) / cell_size;
				if (row >= 0 && row < height)
				{
					y[i] = static_cast<float>(row * cell_size + hud_height - 96);
					velocity_y[i] = 0;
					on_ground[i] = true;
					anim_frame[i] = 0;
					vertical_collision = true;

					float foot_x[3] = { x[i] + 5, x[i] + 27, x[i] + 49 };
					for (int p = 0; p < 3; p++)
					{
						int col = static_cast<int>(foot_x[p]) / cell_size;
						if (row >= 0 && row < height &&
							col >= 0 && col < width &&
							lvl[row][col] == 'T')
						{
							lvl[row][col] = 'C';
							timers[row * width + col] = temporary_block_lifetime;
						}
					}
				}
			}
		}

		if (!vertical_collision)
		{
			velocity_y[i] += 1;
			if (velocity_y[i] > 20) velocity_y[i] = 20;
		}

		if (y[i] + 96 >= screen_y)
		{
			active[i] = false;
		}

		if (rectangles_overlap(player_x, player_y, player_width, player_height,
			x[i], y[i], 54.0f, 96.0f) &&
			damage_cooldown == 0)
		{
			health--;
			damage_cooldown = 60;
		}
	}
}

void draw_jump_warriors(RenderWindow& window, Sprite& sprite1, Sprite& sprite2,
	bool active[], float x[], float y[], int anim_frame[], int facing[], float camera_x)
{
	for (int i = 0; i < max_jump_warriors; i++)
	{
		if (!active[i]) continue;

		Sprite& warrior = anim_frame[i] == 0 ? sprite1 : sprite2;
		warrior.setScale(facing[i] * 1.5f, 1.5f);
		warrior.setPosition(
			x[i] + 27 - camera_x - 32.0f * 1.5f * facing[i],
			y[i] + 96 - 64.0f * 1.5f);
		window.draw(warrior);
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
	const int frame_count = 6;
	const int frame_width = screen_x;
	const int width = (frame_count * frame_width + cell_size - 1) / cell_size;
	const float level_pixel_width = static_cast<float>(frame_count * frame_width);
	char** lvl;
	int* crumbling_block_timers = new int[height * width]();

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

	Text timeText;
	timeText.setFont(hudFont);
	timeText.setCharacterSize(22);
	timeText.setFillColor(Color::White);
	timeText.setPosition(520, 16);

	// Weapon pictures, done by fateh
	// Hud slot 0 is the .44 magnum, slot 1 is the whip and slot 2 is the grenades
	Texture iconTex[3];
	Sprite iconSprite[3];
	const char* iconFiles[3] = { "Data/icon_whip.png", "Data/icon_magnum.png", "Data/icon_grenade.png" };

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
	int bg_view_width = static_cast<int>(
		bg_texture_height * (static_cast<float>(screen_x) / screen_y));
	if (bg_view_width > bg_texture_width)
	{
		bg_view_width = bg_texture_width;
	}
	const float bg_scale_x = static_cast<float>(screen_x) / bg_view_width;
	bgSprite.setScale(
		bg_scale_x,
		static_cast<float>(screen_y) / bg_texture_height);
	bgSprite.setTextureRect(IntRect(0, 0, bg_view_width, bg_texture_height));

	if (!blockTexture.loadFromFile("Data/steel_block.png"))
	{
		cerr << "Failed to load Data/steel_block.png." << endl;
		return 1;
	}
	blockSprite.setTexture(blockTexture);

	if (!steelTexture.loadFromFile("Data/steel_block.png"))
	{
		steelTexture = blockTexture;
		steelSprite.setTexture(steelTexture);
	}
	else
	{
		steelSprite.setTexture(steelTexture);
	}

	Texture crumblingTexture;
	Sprite crumblingSprite;
	if (!crumblingTexture.loadFromFile("Data/cracked_steel_block.png"))
	{
		cerr << "Failed to load Data/cracked_steel_block.png." << endl;
		return 1;
	}
	crumblingSprite.setTexture(crumblingTexture);

	// Music initialisation
	Music lvlMusic;

	if (!lvlMusic.openFromFile("Data/mus.mp3"))
	{
		cerr << "Failed to load Data/mus.mp3." << endl;
		return 1;
	}
	lvlMusic.setVolume(20);
	lvlMusic.setLoop(true);
	lvlMusic.play();

	// player data
	const float level_one_spawn_x = 0;
	const float level_one_spawn_y = 60;
	float player_x = level_one_spawn_x;
	float player_y = level_one_spawn_y;
	int current_frame = 0;
	float speed = 4.0f;          // Left/right walk speed
	float crouch_speed = 2.0f;   // Left/right crouch-run speed
	float jump_power = -16.0f;   // Upar jump karne ki speed
	const float gravity = 1;
	// Player health, starts at 10 hp, done by fateh
	int health = 10;
	int game_time_seconds = 250;
	int game_time_frame_counter = 0;

	// Frames left before the player can be hurt again, stops losing all health in one touch, done by fateh
	int damage_cooldown = 0;
	bool bottom_edge_damage_latched = false;

	// Weapon data; Q cycles weapons and Space uses the selected weapon.
	int current_weapon = 0;        // 0 = whip, 1 = .44 magnum, 2 = grenades
	int magnum_ammo = 15;          // the magnum only has 15 bullets, done by fateh
	int grenades_left = 3;         // only 3 grenades
	const int magnum_damage = 10;
	const int whip_damage = 10;
	const int grenade_damage = 40;
	float bullet_speed = 14;       // pixels the magnum bullet moves every frame, done by fateh
	int shoot_cooldown = 0;        // frames to wait before the next shot or whip swing, done by fateh
	int whip_timer = 0;            // frames left of the whip swing, 0 means the whip is not out, done by fateh
	int gun_timer = 0;             // frames left of the magnum draw-and-fire animation
	int gun_dir = 1;               // direction used while the gun pose is displayed
	int gun_crouching = 0;         // 1 if the gun pose started while crouching
	int gun_aerial = 0;            // 1 if the gun pose started while airborne
	int throw_timer = 0;            // frames left of the grenade throw animation
	int throw_dir = 1;              // direction used while the throw pose is displayed
	int throw_crouching = 0;        // 1 if the throw started while crouching
	int throw_aerial = 0;           // 1 if the throw started while airborne

	// The whip uses the attack pictures that are already in the sprite set, done by fateh
	// Standing whip = hart_14 to hart_18 (index 13 to 17), crouching whip = hart_36 to hart_40 (index 35 to 39), done by fateh
	const int whip_picture_count = 5;    // one swing is made of 5 pictures, done by fateh
	const int whip_picture_delay = 4;    // every picture stays for 4 frames, done by fateh
	const int whip_total_frames = 20;    // 5 pictures x 4 frames = 20 frames for one swing, done by fateh
	int whip_dir = 1;                    // direction the player was facing when the swing started, done by fateh
	int whip_crouching = 0;              // 1 if the swing started while crouching, done by fateh
	bool whip_hit_this_swing = false;

	// Q only switches weapons once per press.
	bool q_was_down = false;

	// Magnum bullet arrays, one slot per bullet, done by fateh
	float bulletX[max_bullets];
	float bulletY[max_bullets];
	float bulletStartX[max_bullets];
	int bulletDir[max_bullets];
	bool bulletActive[max_bullets];
	for (int i = 0; i < max_bullets; i++)
	{
		bulletX[i] = 0;
		bulletY[i] = 0;
		bulletStartX[i] = 0;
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
	int warriorSpawnFrame[max_jump_warriors] = { 1, 2, 3, 4, 5 };
	float warriorSpawnX[max_jump_warriors] = { 1344, 2500, 3584, 4672, 5760 };
	bool warriorSpawned[max_jump_warriors];
	bool warriorActive[max_jump_warriors];
	int warriorHealth[max_jump_warriors];
	bool warriorOnGround[max_jump_warriors];
	float warriorX[max_jump_warriors];
	float warriorY[max_jump_warriors];
	float warriorVelocityY[max_jump_warriors];
	int warriorJumpTimer[max_jump_warriors];
	int warriorFacing[max_jump_warriors];
	int warriorAnimFrame[max_jump_warriors];

	for (int i = 0; i < max_jump_warriors; i++)
	{
		warriorSpawned[i] = false;
		warriorActive[i] = false;
		warriorHealth[i] = 10;
		warriorOnGround[i] = false;
		warriorX[i] = warriorSpawnX[i];
		warriorY[i] = (11 * cell_size) + hud_height - 96 - (2 * cell_size);
		warriorVelocityY[i] = 0;
		warriorJumpTimer[i] = i * 8;
		warriorFacing[i] = 1;
		warriorAnimFrame[i] = 0;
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
	if (!PlayerTexture.loadFromFile("Data/hart_01.png"))
	{
		cerr << "Failed to load Data/hart_01.png." << endl;
		return 1;
	}
	PlayerSprite.setTexture(PlayerTexture);
	PlayerSprite.setScale(base_scale_x, base_scale_y);
	PlayerSprite.setPosition(player_x, player_y);

	Texture spriteFrames[80];
	load_sprite_frames(spriteFrames, PlayerTexture);

	Texture warriorTexture1;
	Texture warriorTexture2;
	Sprite warriorSprite1;
	Sprite warriorSprite2;
	if (!warriorTexture1.loadFromFile("Data/warrior_jump_1.png") ||
		!warriorTexture2.loadFromFile("Data/warrior_jump_2.png"))
	{
		cerr << "Failed to load jumping warrior images." << endl;
		return 1;
	}
	warriorSprite1.setTexture(warriorTexture1);
	warriorSprite2.setTexture(warriorTexture2);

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

	// Build the fixed, hand-authored platform layout.
	reset_level_map(lvl, crumbling_block_timers, height, width);
	float last_safe_x = player_x;
	bool has_last_safe_position = false;

	Event ev;
	// main loop
	while (window.isOpen())
	{
		decrement_game_timer(game_time_seconds, game_time_frame_counter);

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

		// Moving left and right + grounded crouching
		float old_x = player_x;

		bool left_held = Keyboard::isKeyPressed(Keyboard::A);
		bool right_held = Keyboard::isKeyPressed(Keyboard::D);
		crouch_held = (Keyboard::isKeyPressed(Keyboard::S) && onGround) ? 1 : 0;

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

		if (move_dir > 0 && current_frame < frame_count - 1 &&
			player_x + PlayerWidth >= (current_frame + 1) * frame_width)
		{
			current_frame++;
			player_x = static_cast<float>(current_frame * frame_width);
		}
		else if (move_dir < 0 && current_frame > 0 &&
			player_x <= current_frame * frame_width)
		{
			player_x = static_cast<float>(current_frame * frame_width - PlayerWidth);
			current_frame--;
		}

		if (current_frame == frame_count - 1 &&
			player_x > level_pixel_width - PlayerWidth)
		{
			player_x = level_pixel_width - PlayerWidth;
		}

		float camera_x = static_cast<float>(current_frame * frame_width);
		int bg_left = (bg_texture_width - bg_view_width) * current_frame / (frame_count - 1);
		bgSprite.setTextureRect(IntRect(bg_left, 0, bg_view_width, bg_texture_height));

		// Jumping logic
		// Space is now used for shooting so jumping only uses W and Up, done by fateh
		bool want_jump = Keyboard::isKeyPressed(Keyboard::W);
		if (want_jump && onGround)
		{
			velocityY = jump_power;
			onGround = false;
			crouch_held = 0;
			anim_state = 1;
			frame_index = 5;
			frame_tick = 0;
		}

		window.clear();
		player_gravity(lvl, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y, cell_size, hud_height, PlayerHeight, PlayerWidth, height, width);
		if (!onGround)
		{
			crouch_held = 0;
			whip_crouching = 0;
			if (gun_timer > 0)
			{
				gun_crouching = 0;
				gun_aerial = 1;
			}
			if (throw_timer > 0)
			{
				throw_crouching = 0;
				throw_aerial = 1;
			}
			if (anim_state == 2 || anim_state == 3)
			{
				anim_state = 0;
				frame_index = 0;
				frame_tick = 0;
			}
		}
		bool at_bottom_edge = player_y + PlayerHeight >= screen_y;
		if (!at_bottom_edge)
		{
			bottom_edge_damage_latched = false;
		}
		else if (!bottom_edge_damage_latched)
		{
			health--;
			bottom_edge_damage_latched = true;
		}

		bool respawned = false;
		if (health > 0)
		{
			respawned = respawn_actor_on_previous_block(lvl, player_x, player_y, velocityY, onGround,
				health, PlayerWidth, PlayerHeight, cell_size, hud_height, height, width,
				last_safe_x, has_last_safe_position);
		}

		bool level_restarted = false;
		if (health <= 0 || game_time_seconds <= 0)
		{
			level_restarted = true;
			health = 10;
			player_x = level_one_spawn_x;
			player_y = level_one_spawn_y;
			current_frame = 0;
			camera_x = 0;
			bgSprite.setTextureRect(IntRect(0, 0, bg_view_width, bg_texture_height));
			game_time_seconds = 250;
			game_time_frame_counter = 0;
			current_weapon = 0;
			magnum_ammo = 15;
			grenades_left = 3;
			velocityY = 0;
			onGround = false;
			reset_level_map(lvl, crumbling_block_timers, height, width);
			last_safe_x = level_one_spawn_x;
			has_last_safe_position = false;
			bottom_edge_damage_latched = false;
			facing = 1;
			anim_state = 0;
			frame_index = 0;
			frame_tick = 0;
			crouch_held = 0;
			damage_cooldown = 0;
			shoot_cooldown = 0;
			whip_timer = 0;
			whip_hit_this_swing = false;
			gun_timer = 0;
			throw_timer = 0;
			gun_dir = 1;
			gun_crouching = 0;
			gun_aerial = 0;
			throw_dir = 1;
			throw_crouching = 0;
			throw_aerial = 0;
			whip_dir = 1;
			whip_crouching = 0;
			for (int i = 0; i < max_jump_warriors; i++)
			{
				warriorSpawned[i] = false;
				warriorActive[i] = false;
				warriorHealth[i] = 10;
				warriorOnGround[i] = false;
				warriorX[i] = warriorSpawnX[i];
				warriorY[i] = (11 * cell_size) + hud_height - 96 - (2 * cell_size);
				warriorVelocityY[i] = 0;
				warriorJumpTimer[i] = i * 8;
				warriorFacing[i] = 1;
				warriorAnimFrame[i] = 0;
			}
			q_was_down = Keyboard::isKeyPressed(Keyboard::Q);

			for (int i = 0; i < max_bullets; i++)
			{
				bulletX[i] = 0;
				bulletY[i] = 0;
				bulletStartX[i] = 0;
				bulletDir[i] = 1;
				bulletActive[i] = false;
			}
			for (int i = 0; i < max_grenades; i++)
			{
				grenadeX[i] = 0;
				grenadeY[i] = 0;
				grenadeVX[i] = 0;
				grenadeVY[i] = 0;
				grenadeState[i] = 0;
				grenadeTimer[i] = 0;
			}
		}
		if (respawned)
		{
			current_frame = static_cast<int>(player_x / frame_width);
			if (current_frame >= frame_count) current_frame = frame_count - 1;
			camera_x = static_cast<float>(current_frame * frame_width);
			bg_left = (bg_texture_width - bg_view_width) * current_frame / (frame_count - 1);
			bgSprite.setTextureRect(IntRect(bg_left, 0, bg_view_width, bg_texture_height));
		}
		if (onGround)
		{
			last_safe_x = player_x;
			has_last_safe_position = true;
		}
		update_crumbling_blocks(lvl, crumbling_block_timers, onGround, player_x, player_y,
			PlayerWidth, PlayerHeight, cell_size, hud_height, height, width);
		update_jump_warriors(lvl, crumbling_block_timers, warriorSpawnFrame,
			warriorSpawned, warriorActive, warriorHealth, warriorOnGround, warriorX, warriorY, warriorVelocityY,
			warriorJumpTimer, warriorFacing, warriorAnimFrame,
			damage_cooldown, health, player_x, player_y,
			PlayerWidth, PlayerHeight, current_frame,
			cell_size, hud_height, height, width);
		show_jump(onGround, frame_index);
		display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, steelTexture, steelSprite,
			crumblingSprite, height, width, cell_size, hud_height, camera_x);

		// Count down the hurt timer, done by fateh
		if (damage_cooldown > 0)
		{
			damage_cooldown--;
		}

		// Q cycles to the next weapon that still has ammunition.
		bool q_down = Keyboard::isKeyPressed(Keyboard::Q);
		if (q_down && !q_was_down && !level_restarted)
		{
			for (int i = 0; i < 3; i++)
			{
				current_weapon = (current_weapon + 1) % 3;
				if ((current_weapon != 1 || magnum_ammo > 0) &&
					(current_weapon != 2 || grenades_left > 0))
				{
					break;
				}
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
		if (gun_timer > 0)
		{
			gun_timer--;
		}
		if (throw_timer > 0)
		{
			throw_timer--;
		}

		// Space uses the chosen weapon: the magnum shoots a bullet, the whip swings, done by fateh
		if (Keyboard::isKeyPressed(Keyboard::Space) && shoot_cooldown == 0 &&
			health > 0 && !level_restarted)
		{
			if (current_weapon == 0 && whip_timer == 0)
			{
				// Remember the direction and if the player is crouching, they stay the same for the whole swing, done by fateh
				whip_timer = whip_total_frames;
				whip_dir = facing;
				whip_crouching = crouch_held;
				whip_hit_this_swing = false;
				shoot_cooldown = 25;
			}
			else if (current_weapon == 1 && magnum_ammo > 0)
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

				spawn_bullet(bulletX, bulletY, bulletStartX, bulletDir, bulletActive, gun_x, gun_y - bullet_h / 2, facing);
				magnum_ammo = magnum_ammo - 1;
				shoot_cooldown = 25;
				gun_timer = 10;
				gun_dir = facing;
				gun_crouching = crouch_held;
				gun_aerial = onGround ? 0 : 1;

				// When the magnum is empty go to the whip, done by fateh
				if (magnum_ammo == 0)
				{
					current_weapon = 0;
				}
			}
			else if (current_weapon == 2 && grenades_left > 0)
			{
				float throw_y = player_y + (crouch_held == 1 ? 50 : 20);
				float throw_x = player_x + PlayerWidth / 2 - 8 + facing * 20;

				if (spawn_grenade(grenadeX, grenadeY, grenadeVX, grenadeVY,
					grenadeState, grenadeTimer, throw_x, throw_y, facing))
				{
					grenades_left--;
					shoot_cooldown = 25;
					throw_timer = 20;
					throw_dir = facing;
					throw_crouching = crouch_held;
					throw_aerial = onGround ? 0 : 1;
				}
			}
		}

		if (whip_timer > 0 && !whip_hit_this_swing)
		{
			const float whip_range = cell_size / 2.0f;
			float whip_left = player_x - whip_range;
			float whip_width = PlayerWidth + whip_range * 2.0f;
			for (int enemy = 0; enemy < max_jump_warriors; enemy++)
			{
				float warrior_left = warriorX[enemy] - 21.0f;
				if (warriorActive[enemy] &&
					rectangles_overlap(whip_left, player_y, whip_width, PlayerHeight,
						warrior_left, warriorY[enemy], 96.0f, 96.0f))
				{
					warriorHealth[enemy] -= whip_damage;
					if (warriorHealth[enemy] <= 0)
					{
						warriorHealth[enemy] = 0;
						warriorActive[enemy] = false;
					}
					whip_hit_this_swing = true;
					break;
				}
			}
		}

		// Move the bullets and the grenades, done by fateh
		update_bullets(lvl, bulletX, bulletY, bulletStartX, bulletDir, bulletActive,
			bullet_speed, bulletTex, warriorActive, warriorHealth, warriorX, warriorY,
			magnum_damage, cell_size, hud_height, height, width, camera_x);
		update_grenades(lvl, grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer,
			warriorActive, warriorHealth, warriorX, warriorY, explosionTex,
			grenade_damage, cell_size, hud_height, height, width);

		// Normally the walking, standing or jumping picture is drawn, done by fateh
		int draw_index = frame_index;
		int draw_dir = facing;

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
			}
			else
			{
				// Standing or running whip, done by fateh
				draw_index = 13 + whip_step;
			}
		}
		else if (gun_timer > 0)
		{
			int gun_step = gun_timer > 5 ? 0 : 1;
			draw_dir = gun_dir;

			if (gun_aerial == 1)
			{
				draw_index = 42 + gun_step;
			}
			else if (gun_crouching == 1)
			{
				draw_index = 44 + gun_step;
			}
			else
			{
				draw_index = 40 + gun_step;
			}
		}
		else if (throw_timer > 0)
		{
			int throw_step = (20 - throw_timer) / 5;
			if (throw_step > 3)
			{
				throw_step = 3;
			}
			draw_dir = throw_dir;

			if (throw_aerial == 1)
			{
				draw_index = 51 + throw_step;
			}
			else if (throw_crouching == 1)
			{
				draw_index = 55 + throw_step;
			}
			else
			{
				draw_index = 46 + throw_step;
			}
		}

		PlayerSprite.setTexture(spriteFrames[draw_index]);
		int frame_width = spriteFrames[draw_index].getSize().x;
		int sprite_origin_y = get_sprite_feet_y(draw_index);
		PlayerSprite.setScale(draw_dir * base_scale_x, base_scale_y);
		PlayerSprite.setPosition(
			player_x + PlayerWidth / 2.0f - camera_x -
				(frame_width / 2.0f) * draw_dir * base_scale_x,
			player_y + PlayerHeight - sprite_origin_y * base_scale_y);
		window.draw(PlayerSprite);

		draw_jump_warriors(window, warriorSprite1, warriorSprite2,
			warriorActive, warriorX, warriorY, warriorAnimFrame,
			warriorFacing, camera_x);

		// Draw the bullets and grenades after the player, done by fateh
		draw_bullets(window, bulletSprite, bulletTex, bulletX, bulletY, bulletDir, bulletActive, camera_x);
		draw_grenades(window, grenadeSprite, explosionSprite, explosionTex, grenadeX, grenadeY, grenadeState, camera_x);


		window.draw(scoreboard);

		// Update the health number on the HUD and draw it, done by fateh
		char numeric_text[sizeof(int) * 3 + 2];
		int_to_chars(health, numeric_text);
		healthText.setString(numeric_text);
		window.draw(healthText);
		int_to_chars(game_time_seconds, numeric_text);
		timeText.setString(numeric_text);
		window.draw(timeText);

		// Draw the weapon icons and their ammo in the hud, the weapon in your hand is yellow, done by fateh
		char weapon_text[sizeof(int) * 3 + 4];
		weapon_text[0] = 'Q';
		weapon_text[1] = ':';
		int_to_chars(magnum_ammo, weapon_text + 2);
		weaponText[0].setString("Q:INF");
		weaponText[1].setString(weapon_text);
		int_to_chars(grenades_left, weapon_text + 2);
		weaponText[2].setString(weapon_text);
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
	delete[] crumbling_block_timers;
	for (int i = 0; i < height; i++)
	{
		delete[] lvl[i];
	}
	delete[] lvl;

	return 0;
}