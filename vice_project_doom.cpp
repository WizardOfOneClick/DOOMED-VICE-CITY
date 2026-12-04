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

// Size of the warrior body, every hit check uses this same box, done by fateh
const int warrior_width = 54;
const int warrior_height = 96;

// Spiked crawlers walk on platforms, flying insects hover along a flight path, every hit check uses these boxes
const int max_crawlers = 4;
const int max_flies = 6;
const int crawler_width = 60;
const int crawler_height = 64;
const float crawler_scale = 1.5f;        // the crawler picture is 64 x 64 and is drawn 1.5 times bigger
const float crawler_speed = 1.5f;
const int fly_width = 66;
const int fly_height = 44;
const float fly_scale = 1.5f;            // the fly picture is 64 x 64 and is drawn 1.5 times bigger
const float fly_speed = 2.0f;
const int fly_patrol_range = 250;        // how far a fly flies to the left and to the right of where it appeared

// Powerup values, done by fateh
const int max_powerups = 12;
const int powerup_ammo = 0;
const int powerup_health = 1;
const int powerup_time = 2;
const int powerup_jump = 3;
const int powerup_size = 64;
const int max_health = 10;
const int max_stored_health = 10;
const int health_pickup_amount = 10;
const int health_pickup_interval = 1500;   // 25 seconds at 60 frames per second, done by fateh
const int health_pickup_life = 360;        // 6 seconds, done by fateh
const int shield_frames = 240;             // 4 seconds of 75% less damage, done by fateh
const int time_dilation_frames = 420;      // 7 seconds, done by fateh
const int damage_boost_frames = 600;       // 10 seconds, done by fateh
const int ammo_pickup_amount = 5;
const int ammo_pickup_life = 600;          // a dropped ammo pickup stays 10 seconds, done by fateh
const int ammo_drop_chance = 60;           // percent chance a killed spiked crawler drops ammo or a damage boost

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

// Hurts the first active enemy of one group (crawlers or flies) that touches the given box, returns true if one was hit
bool damage_first_enemy_in_group(int count, bool active[], int health[], float x[], float y[],
	float enemy_w, float enemy_h, float hit_x, float hit_y, float hit_w, float hit_h, int damage)
{
	for (int i = 0; i < count; i++)
	{
		if (active[i] &&
			rectangles_overlap(hit_x, hit_y, hit_w, hit_h, x[i], y[i], enemy_w, enemy_h))
		{
			health[i] -= damage;
			if (health[i] <= 0)
			{
				health[i] = 0;
				active[i] = false;
			}
			return true;
		}
	}
	return false;
}

// Grenade blast on one group of enemies, uses up the damage the grenade has left
void explode_on_group(int count, bool active[], int health[], float x[], float y[],
	float enemy_w, float enemy_h, float blast_x, float blast_y, float blast_w, float blast_h,
	int& remaining_damage)
{
	for (int i = 0; i < count && remaining_damage > 0; i++)
	{
		if (active[i] &&
			rectangles_overlap(blast_x, blast_y, blast_w, blast_h, x[i], y[i], enemy_w, enemy_h))
		{
			int damage = health[i] < remaining_damage ? health[i] : remaining_damage;
			health[i] -= damage;
			remaining_damage -= damage;
			if (health[i] <= 0)
			{
				health[i] = 0;
				active[i] = false;
			}
		}
	}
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
	float warriorX[], float warriorY[],
	bool crawlerActive[], int crawlerHealth[], float crawlerX[], float crawlerY[],
	bool flyActive[], int flyHealth[], float flyX[], float flyY[], int warrior_damage,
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
				float warrior_left = warriorX[enemy];
				if (warriorActive[enemy] &&
					rectangles_overlap(bulletX[i], bulletY[i], bullet_w, bullet_h,
						warrior_left, warriorY[enemy], warrior_width, warrior_height))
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

			// A bullet that is still flying can also hit a spiked crawler or a flying insect
			if (bulletActive[i] &&
				damage_first_enemy_in_group(max_crawlers, crawlerActive, crawlerHealth, crawlerX, crawlerY,
					crawler_width, crawler_height, bulletX[i], bulletY[i], bullet_w, bullet_h, warrior_damage))
			{
				bulletActive[i] = false;
			}
			if (bulletActive[i] &&
				damage_first_enemy_in_group(max_flies, flyActive, flyHealth, flyX, flyY,
					fly_width, fly_height, bulletX[i], bulletY[i], bullet_w, bullet_h, warrior_damage))
			{
				bulletActive[i] = false;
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
	float warriorX[], float warriorY[],
	bool crawlerActive[], int crawlerHealth[], float crawlerX[], float crawlerY[],
	bool flyActive[], int flyHealth[], float flyX[], float flyY[],
	Texture& explosionTex, int grenade_damage,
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
					float warrior_left = warriorX[enemy];
					if (warriorActive[enemy] &&
						rectangles_overlap(explosion_left, explosion_top,
							explosion_width, explosion_height,
							warrior_left, warriorY[enemy], warrior_width, warrior_height))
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

				// The blast also kills spiked crawlers and flying insects
				explode_on_group(max_crawlers, crawlerActive, crawlerHealth, crawlerX, crawlerY,
					crawler_width, crawler_height, explosion_left, explosion_top,
					explosion_width, explosion_height, remaining_damage);
				explode_on_group(max_flies, flyActive, flyHealth, flyX, flyY,
					fly_width, fly_height, explosion_left, explosion_top,
					explosion_width, explosion_height, remaining_damage);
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

// Small random number generator so no extra library is needed, gives a number from 0 to limit - 1, done by fateh
int random_number(unsigned int& state, int limit)
{
	state = state * 1664525u + 1013904223u;
	return static_cast<int>((state >> 16) % static_cast<unsigned int>(limit));
}

// Takes health away from the player, while the shield is on only a quarter of the damage gets through, done by fateh
void hurt_player(int& health, int& damage_quarters, int shield_timer, int amount)
{
	int quarters = amount * 4;
	if (shield_timer > 0)
	{
		quarters = amount;
	}

	damage_quarters = damage_quarters + quarters;
	while (damage_quarters >= 4)
	{
		health--;
		damage_quarters = damage_quarters - 4;
	}
}

// Heals the player up to max_health, whatever does not fit is kept for the next life, done by fateh
void give_health(int& health, int& stored_health, int amount)
{
	int room = max_health - health;
	if (room < 0)
	{
		room = 0;
	}

	int healed = amount < room ? amount : room;
	health = health + healed;
	stored_health = stored_health + (amount - healed);
	if (stored_health > max_stored_health)
	{
		stored_health = max_stored_health;
	}
}

// Empties every powerup slot, done by fateh
void clear_powerups(int powerupType[], float powerupX[], float powerupY[], float powerupVY[],
	int powerupLife[], bool powerupActive[])
{
	for (int i = 0; i < max_powerups; i++)
	{
		powerupType[i] = 0;
		powerupX[i] = 0;
		powerupY[i] = 0;
		powerupVY[i] = 0;
		powerupLife[i] = 0;
		powerupActive[i] = false;
	}
}

// Puts a powerup in the first free slot, life is the frames it stays (-1 means it never disappears), done by fateh
bool spawn_powerup(int type, float x, float y, int life, int powerupType[], float powerupX[],
	float powerupY[], float powerupVY[], int powerupLife[], bool powerupActive[])
{
	for (int i = 0; i < max_powerups; i++)
	{
		if (powerupActive[i] == false)
		{
			powerupType[i] = type;
			powerupX[i] = x;
			powerupY[i] = y;
			powerupVY[i] = 0;
			powerupLife[i] = life;
			powerupActive[i] = true;
			return true;
		}
	}
	return false;
}

// The powerups that are placed by hand in the level, they stay until they are picked up, done by fateh
void place_level_powerups(int cell_size, int hud_height, int powerupType[], float powerupX[],
	float powerupY[], float powerupVY[], int powerupLife[], bool powerupActive[])
{
	float floor_y = static_cast<float>(11 * cell_size + hud_height - powerup_size);

	// Double jump on the floor of the second screen, done by fateh
	spawn_powerup(powerup_jump, static_cast<float>(24 * cell_size), floor_y, -1,
		powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);

	// Time dilation on the floor of the third and the fifth screen, done by fateh
	spawn_powerup(powerup_time, static_cast<float>(50 * cell_size), floor_y, -1,
		powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
	spawn_powerup(powerup_time, static_cast<float>(85 * cell_size), floor_y, -1,
		powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
}

// Health pickup appears on top of a random block of the screen the player is in, done by fateh
bool spawn_random_health_pickup(char** lvl, unsigned int& random_state, int current_frame, int frame_width,
	int cell_size, int hud_height, int height, int width, int powerupType[], float powerupX[],
	float powerupY[], float powerupVY[], int powerupLife[], bool powerupActive[])
{
	int first_col = current_frame * frame_width / cell_size;
	int cols_on_screen = frame_width / cell_size - 1;

	for (int attempt = 0; attempt < 30; attempt++)
	{
		int col = first_col + 1 + random_number(random_state, cols_on_screen);
		if (col >= width)
		{
			continue;
		}

		// Find the highest block in this column, done by fateh
		for (int row = 0; row < height; row++)
		{
			char tile = lvl[row][col];
			if (tile == '#' || tile == 'S' || tile == 'T' || tile == 'C')
			{
				if (row >= 1)
				{
					return spawn_powerup(powerup_health, static_cast<float>(col * cell_size),
						static_cast<float>(row * cell_size + hud_height - powerup_size), health_pickup_life,
						powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
				}
				break;
			}
		}
	}
	return false;
}

// When a spiked crawler has been killed (not when it fell off the screen) it may drop the ammo / damage boost pickup
void check_crawler_drops(bool crawlerSpawned[], bool crawlerActive[], int crawlerHealth[],
	bool crawlerDropChecked[], float crawlerX[], float crawlerY[], unsigned int& random_state,
	int powerupType[], float powerupX[], float powerupY[], float powerupVY[], int powerupLife[],
	bool powerupActive[])
{
	for (int i = 0; i < max_crawlers; i++)
	{
		if (crawlerSpawned[i] && !crawlerActive[i] && crawlerHealth[i] <= 0 && !crawlerDropChecked[i])
		{
			crawlerDropChecked[i] = true;
			if (random_number(random_state, 100) < ammo_drop_chance)
			{
				float drop_x = crawlerX[i] + crawler_width / 2.0f - powerup_size / 2.0f;
				if (drop_x < 0)
				{
					drop_x = 0;
				}
				float drop_y = crawlerY[i] + crawler_height - powerup_size;
				spawn_powerup(powerup_ammo, drop_x, drop_y, ammo_pickup_life,
					powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
			}
		}
	}
}

// Powerups fall until they stand on a block, count down their life and disappear when it ends, done by fateh
void update_powerups(char** lvl, float powerupX[], float powerupY[], float powerupVY[], int powerupLife[],
	bool powerupActive[], int cell_size, int hud_height, int height, int width)
{
	for (int i = 0; i < max_powerups; i++)
	{
		if (!powerupActive[i]) continue;

		if (powerupLife[i] > 0)
		{
			powerupLife[i]--;
			if (powerupLife[i] == 0)
			{
				powerupActive[i] = false;
				continue;
			}
		}

		powerupY[i] = powerupY[i] + powerupVY[i];
		float foot_y = powerupY[i] + powerup_size + 1 - hud_height;
		float middle_x = powerupX[i] + powerup_size / 2.0f;

		if (powerupVY[i] >= 0 && foot_y >= 0 && is_block(middle_x, foot_y, cell_size, height, width, lvl))
		{
			int row = static_cast<int>(foot_y) / cell_size;
			powerupY[i] = static_cast<float>(row * cell_size + hud_height - powerup_size);
			powerupVY[i] = 0;
		}
		else
		{
			powerupVY[i] = powerupVY[i] + 1;
			if (powerupVY[i] > 12)
			{
				powerupVY[i] = 12;
			}
		}

		// Fell out of the level, done by fateh
		if (powerupY[i] >= screen_y)
		{
			powerupActive[i] = false;
		}
	}
}

// Returns the type of a powerup the player is touching (and removes it), or -1 if there is none, done by fateh
int collect_powerup(float player_x, float player_y, int player_width, int player_height,
	int powerupType[], float powerupX[], float powerupY[], bool powerupActive[])
{
	for (int i = 0; i < max_powerups; i++)
	{
		if (powerupActive[i] &&
			rectangles_overlap(player_x, player_y, static_cast<float>(player_width), static_cast<float>(player_height),
				powerupX[i], powerupY[i], static_cast<float>(powerup_size), static_cast<float>(powerup_size)))
		{
			powerupActive[i] = false;
			return powerupType[i];
		}
	}
	return -1;
}

// Draws the powerups in the level, they blink in their last 2 seconds, done by fateh
void draw_powerups(RenderWindow& window, Sprite powerupSprite[], int powerupType[], float powerupX[],
	float powerupY[], int powerupLife[], bool powerupActive[], float camera_x)
{
	for (int i = 0; i < max_powerups; i++)
	{
		if (!powerupActive[i]) continue;

		if (powerupLife[i] >= 0 && powerupLife[i] < 120 && (powerupLife[i] / 8) % 2 == 0)
		{
			continue;
		}

		int type = powerupType[i];
		powerupSprite[type].setPosition(powerupX[i] - camera_x, powerupY[i]);
		window.draw(powerupSprite[type]);
	}
}

// Small icons with the seconds left of every effect that is running, under the hud, done by fateh
void draw_effect_hud(RenderWindow& window, Sprite powerupSprite[], Text effectText[], int time_dilation_timer,
	int shield_timer, int damage_boost_timer, bool has_double_jump, int hud_height)
{
	int effect_icon[4] = { powerup_time, powerup_health, powerup_ammo, powerup_jump };
	int effect_left[4] = { time_dilation_timer, shield_timer, damage_boost_timer, has_double_jump ? 1 : 0 };
	int shown = 0;

	for (int i = 0; i < 4; i++)
	{
		if (effect_left[i] <= 0) continue;

		float slot_x = 24.0f + shown * 130.0f;
		float slot_y = hud_height + 8.0f;

		Sprite& icon = powerupSprite[effect_icon[i]];
		icon.setScale(0.5f, 0.5f);
		icon.setPosition(slot_x, slot_y);
		window.draw(icon);
		icon.setScale(1.0f, 1.0f);

		if (i == 3)
		{
			effectText[i].setString("ON");
		}
		else
		{
			char number_text[16];
			int_to_chars((effect_left[i] + 59) / 60, number_text);
			int end = 0;
			while (number_text[end] != '\0')
			{
				end++;
			}
			number_text[end] = 's';
			number_text[end + 1] = '\0';
			effectText[i].setString(number_text);
		}
		effectText[i].setPosition(slot_x + 38.0f, slot_y + 2.0f);
		window.draw(effectText[i]);
		shown++;
	}
}

void update_jump_warriors(char** lvl, int timers[], int spawn_frame[],
	bool spawned[], bool active[], int enemy_health[], bool on_ground[], float x[], float y[], float velocity_y[],
	int jump_timer[], int facing[], int anim_frame[], int& damage_cooldown,
	int& health, int& damage_quarters, int shield_timer, float player_x, float player_y,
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
			x[i], y[i], warrior_width, warrior_height) &&
			damage_cooldown == 0)
		{
			hurt_player(health, damage_quarters, shield_timer, 1);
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

// Row of the highest steel platform in this column that has two free tiles above it, -1 if there is none
int find_platform_row(char** lvl, int col, int width)
{
	if (col < 0 || col >= width) return -1;

	for (int row = 11; row >= 8; row--)
	{
		if (lvl[row][col] == 'S' && lvl[row - 1][col] == ' ' && lvl[row - 2][col] == ' ')
		{
			return row;
		}
	}
	return -1;
}

// Picks a random platform on the crawler's screen and puts the crawler on it, returns false if the screen has no platform
bool place_crawler_on_platform(char** lvl, int spawn_frame, unsigned int& random_state, int frame_width,
	int cell_size, int hud_height, int width, float& x, float& y)
{
	int first_col = spawn_frame * frame_width / cell_size;
	int cols_on_screen = frame_width / cell_size;
	int row = -1;
	int col = 0;

	for (int attempt = 0; attempt < 40 && row == -1; attempt++)
	{
		col = first_col + 2 + random_number(random_state, cols_on_screen - 4);
		row = find_platform_row(lvl, col, width);
	}

	// Nothing found by luck, so look at every column of the screen one by one
	for (int c = first_col + 2; c < first_col + cols_on_screen - 2 && row == -1; c++)
	{
		col = c;
		row = find_platform_row(lvl, col, width);
	}

	if (row == -1) return false;

	x = static_cast<float>(col * cell_size) + (cell_size - crawler_width) / 2.0f;
	y = static_cast<float>(row * cell_size + hud_height - crawler_height);
	return true;
}

// Spiked crawlers appear when the player reaches their screen, walk to and fro on their platform and hurt only by touching
void update_crawlers(char** lvl, int spawn_frame[], bool spawned[], bool active[], int enemy_health[],
	bool on_ground[], float x[], float y[], float velocity_y[], int dir[], int anim_frame[], int anim_tick[],
	int& damage_cooldown, int& health, int& damage_quarters, int shield_timer,
	float player_x, float player_y, const int player_width, const int player_height,
	int current_frame, unsigned int& random_state, int frame_width, float level_width,
	const int cell_size, const int hud_height, const int height, const int width)
{
	for (int i = 0; i < max_crawlers; i++)
	{
		if (!spawned[i] && spawn_frame[i] == current_frame)
		{
			spawned[i] = true;
			enemy_health[i] = 10;
			if (place_crawler_on_platform(lvl, spawn_frame[i], random_state, frame_width,
				cell_size, hud_height, width, x[i], y[i]))
			{
				active[i] = true;
				on_ground[i] = true;
				velocity_y[i] = 0;
				dir[i] = random_number(random_state, 2) == 0 ? -1 : 1;
				anim_frame[i] = 0;
				anim_tick[i] = 0;
			}
		}

		if (!active[i]) continue;

		// Walk forward, turn around at a wall, at the end of the platform or at the end of the level
		float next_x = x[i] + dir[i] * crawler_speed;
		float front_x = dir[i] == 1 ? next_x + crawler_width : next_x;
		float front_foot_x = dir[i] == 1 ? next_x + crawler_width - 2 : next_x + 2;

		bool turn = false;
		if (next_x < 0 || next_x + crawler_width > level_width)
		{
			turn = true;
		}
		if (is_block(front_x, y[i] + crawler_height / 2 - hud_height, cell_size, height, width, lvl) ||
			is_block(front_x, y[i] + crawler_height - 4 - hud_height, cell_size, height, width, lvl))
		{
			turn = true;
		}
		if (on_ground[i] &&
			!is_block(front_foot_x, y[i] + crawler_height + 1 - hud_height, cell_size, height, width, lvl))
		{
			turn = true;
		}

		if (turn)
		{
			dir[i] = -dir[i];
		}
		else
		{
			x[i] = next_x;
		}

		// Gravity, so a crawler falls when the crumbling block under it breaks
		y[i] += velocity_y[i];
		on_ground[i] = false;

		if (velocity_y[i] >= 0)
		{
			float foot_y = y[i] + crawler_height + 1 - hud_height;
			bool hit_floor =
				is_block(x[i] + 5, foot_y, cell_size, height, width, lvl) ||
				is_block(x[i] + crawler_width / 2, foot_y, cell_size, height, width, lvl) ||
				is_block(x[i] + crawler_width - 5, foot_y, cell_size, height, width, lvl);

			if (hit_floor)
			{
				int row = static_cast<int>(foot_y) / cell_size;
				if (row >= 0 && row < height)
				{
					y[i] = static_cast<float>(row * cell_size + hud_height - crawler_height);
					velocity_y[i] = 0;
					on_ground[i] = true;
				}
			}
		}

		if (!on_ground[i])
		{
			velocity_y[i] += 1;
			if (velocity_y[i] > 20) velocity_y[i] = 20;
		}

		// Two pictures, switched every 10 frames
		anim_tick[i]++;
		if (anim_tick[i] >= 10)
		{
			anim_tick[i] = 0;
			anim_frame[i] = 1 - anim_frame[i];
		}

		// A crawler that fell off the screen is gone (it does not count as killed)
		if (y[i] + crawler_height >= screen_y)
		{
			active[i] = false;
			continue;
		}

		if (rectangles_overlap(player_x, player_y, player_width, player_height,
			x[i], y[i], crawler_width, crawler_height) &&
			damage_cooldown == 0)
		{
			hurt_player(health, damage_quarters, shield_timer, 1);
			damage_cooldown = 60;
		}
	}
}

// The crawler pictures face right, so scale -1 turns them to the left
void draw_crawlers(RenderWindow& window, Sprite& sprite1, Sprite& sprite2,
	bool active[], float x[], float y[], int anim_frame[], int dir[], float camera_x)
{
	for (int i = 0; i < max_crawlers; i++)
	{
		if (!active[i]) continue;

		Sprite& crawler = anim_frame[i] == 0 ? sprite1 : sprite2;
		crawler.setScale(dir[i] * crawler_scale, crawler_scale);
		// The body in the picture is centred at x = 33 and its feet are at the bottom (y = 64)
		crawler.setPosition(
			x[i] + crawler_width / 2.0f - camera_x - 33.0f * crawler_scale * dir[i],
			y[i] + crawler_height - 64.0f * crawler_scale);
		window.draw(crawler);
	}
}

// Flying insects appear when the player reaches their screen, then fly to and fro on a bobbing flight path
void update_flies(int spawn_frame[], bool spawned[], bool active[], int enemy_health[],
	float x[], float y[], float base_y[], float min_x[], float max_x[], int dir[], int timer[],
	int anim_frame[], int anim_tick[],
	int& damage_cooldown, int& health, int& damage_quarters, int shield_timer,
	float player_x, float player_y, const int player_width, const int player_height,
	int current_frame, unsigned int& random_state, int frame_width, float level_width)
{
	const float flight_heights[3] = { 490.0f, 570.0f, 650.0f };

	for (int i = 0; i < max_flies; i++)
	{
		if (!spawned[i] && spawn_frame[i] == current_frame)
		{
			spawned[i] = true;
			active[i] = true;
			enemy_health[i] = 10;

			// Somewhere on the screen, not right at its left edge where the player walks in
			x[i] = static_cast<float>(current_frame * frame_width + 250 + random_number(random_state, frame_width - 500));
			base_y[i] = flight_heights[random_number(random_state, 3)];
			y[i] = base_y[i];
			dir[i] = random_number(random_state, 2) == 0 ? -1 : 1;
			timer[i] = random_number(random_state, 120);
			anim_frame[i] = 0;
			anim_tick[i] = 0;

			min_x[i] = x[i] - fly_patrol_range;
			if (min_x[i] < 0) min_x[i] = 0;
			max_x[i] = x[i] + fly_patrol_range;
			if (max_x[i] > level_width - fly_width) max_x[i] = level_width - fly_width;
		}

		if (!active[i]) continue;

		x[i] += dir[i] * fly_speed;
		if (x[i] <= min_x[i])
		{
			x[i] = min_x[i];
			dir[i] = 1;
		}
		else if (x[i] >= max_x[i])
		{
			x[i] = max_x[i];
			dir[i] = -1;
		}

		// Up and down movement: the timer counts up to 60 and back down, no extra library is needed
		timer[i]++;
		int phase = timer[i] % 120;
		int up_down = phase < 60 ? phase : 120 - phase;
		y[i] = base_y[i] + (up_down - 30) * 1.2f;

		// The wings flap every 8 frames
		anim_tick[i]++;
		if (anim_tick[i] >= 8)
		{
			anim_tick[i] = 0;
			anim_frame[i] = 1 - anim_frame[i];
		}

		if (rectangles_overlap(player_x, player_y, player_width, player_height,
			x[i], y[i], fly_width, fly_height) &&
			damage_cooldown == 0)
		{
			hurt_player(health, damage_quarters, shield_timer, 1);
			damage_cooldown = 60;
		}
	}
}

// The fly pictures face right too, the body is centred at x = 33 and y = 48 inside the 64 x 64 picture
void draw_flies(RenderWindow& window, Sprite& sprite1, Sprite& sprite2,
	bool active[], float x[], float y[], int anim_frame[], int dir[], float camera_x)
{
	for (int i = 0; i < max_flies; i++)
	{
		if (!active[i]) continue;

		Sprite& fly = anim_frame[i] == 0 ? sprite1 : sprite2;
		fly.setScale(dir[i] * fly_scale, fly_scale);
		fly.setPosition(
			x[i] + fly_width / 2.0f - camera_x - 33.0f * fly_scale * dir[i],
			y[i] + fly_height / 2.0f - 48.0f * fly_scale);
		window.draw(fly);
	}
}

// Puts every spiked crawler back to its start values, each one is placed on a random platform when its screen is reached
void reset_crawlers(bool crawlerSpawned[], bool crawlerActive[], int crawlerHealth[], bool crawlerOnGround[],
	float crawlerX[], float crawlerY[], float crawlerVelocityY[], int crawlerDir[],
	int crawlerAnimFrame[], int crawlerAnimTick[], bool crawlerDropChecked[])
{
	for (int i = 0; i < max_crawlers; i++)
	{
		crawlerSpawned[i] = false;
		crawlerActive[i] = false;
		crawlerHealth[i] = 10;
		crawlerOnGround[i] = false;
		crawlerX[i] = 0;
		crawlerY[i] = 0;
		crawlerVelocityY[i] = 0;
		crawlerDir[i] = 1;
		crawlerAnimFrame[i] = 0;
		crawlerAnimTick[i] = 0;
		crawlerDropChecked[i] = false;
	}
}

// Puts every flying insect back to its start values, each one gets a random place and height when its screen is reached
void reset_flies(bool flySpawned[], bool flyActive[], int flyHealth[], float flyX[], float flyY[],
	float flyBaseY[], float flyMinX[], float flyMaxX[], int flyDir[], int flyTimer[],
	int flyAnimFrame[], int flyAnimTick[])
{
	for (int i = 0; i < max_flies; i++)
	{
		flySpawned[i] = false;
		flyActive[i] = false;
		flyHealth[i] = 10;
		flyX[i] = 0;
		flyY[i] = 0;
		flyBaseY[i] = 0;
		flyMinX[i] = 0;
		flyMaxX[i] = 0;
		flyDir[i] = 1;
		flyTimer[i] = 0;
		flyAnimFrame[i] = 0;
		flyAnimTick[i] = 0;
	}
}

// Empties every magnum bullet slot, done by fateh
void reset_bullets(float bulletX[], float bulletY[], float bulletStartX[], int bulletDir[], bool bulletActive[])
{
	for (int i = 0; i < max_bullets; i++)
	{
		bulletX[i] = 0;
		bulletY[i] = 0;
		bulletStartX[i] = 0;
		bulletDir[i] = 1;
		bulletActive[i] = false;
	}
}

// Empties every grenade slot, done by fateh
void reset_grenades(float grenadeX[], float grenadeY[], float grenadeVX[], float grenadeVY[],
	int grenadeState[], int grenadeTimer[])
{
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

// Puts every warrior back to its start values, they appear again when the player reaches their screen, done by fateh
void reset_warriors(bool warriorSpawned[], bool warriorActive[], int warriorHealth[], bool warriorOnGround[],
	float warriorX[], float warriorY[], float warriorVelocityY[], int warriorJumpTimer[],
	int warriorFacing[], int warriorAnimFrame[], float warriorSpawnX[], bool warriorDropChecked[], int cell_size, int hud_height)
{
	for (int i = 0; i < max_jump_warriors; i++)
	{
		warriorSpawned[i] = false;
		warriorActive[i] = false;
		warriorHealth[i] = 10;
		warriorOnGround[i] = false;
		warriorX[i] = warriorSpawnX[i];
		warriorY[i] = (11 * cell_size) + hud_height - warrior_height - (2 * cell_size);
		warriorVelocityY[i] = 0;
		warriorJumpTimer[i] = i * 8;
		warriorFacing[i] = 1;
		warriorAnimFrame[i] = 0;
		warriorDropChecked[i] = false;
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
	int health = max_health;
	int game_time_seconds = 250;
	int game_time_frame_counter = 0;

	// Frames left before the player can be hurt again, stops losing all health in one touch, done by fateh
	int damage_cooldown = 0;
	bool bottom_edge_damage_latched = false;

	// Powerup data, done by fateh
	unsigned int random_state = 2463534242u;
	int game_frame = 0;                      // counts every frame, used for the half speed of time dilation, done by fateh
	int stored_health = 0;                   // extra health that is carried into the next life, done by fateh
	int damage_quarters = 0;                 // damage that is waiting to become a full hp while the shield is on, done by fateh
	int shield_timer = 0;                    // frames left of the 75% less damage effect, done by fateh
	int time_dilation_timer = 0;             // frames left of time dilation, done by fateh
	int damage_boost_timer = 0;              // frames left of the magnum damage boost, done by fateh
	bool has_double_jump = false;
	bool double_jump_used = false;           // the mid-air jump is used until the player lands, done by fateh
	bool w_was_down = false;                 // so one press of W gives only one jump, done by fateh
	const float double_jump_power = -14.0f;
	int health_spawn_timer = 0;
	int powerupType[max_powerups];
	float powerupX[max_powerups];
	float powerupY[max_powerups];
	float powerupVY[max_powerups];
	int powerupLife[max_powerups];
	bool powerupActive[max_powerups];
	clear_powerups(powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
	place_level_powerups(cell_size, hud_height, powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);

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
	reset_bullets(bulletX, bulletY, bulletStartX, bulletDir, bulletActive);

	// Grenade arrays, one slot per grenade, done by fateh
	float grenadeX[max_grenades];
	float grenadeY[max_grenades];
	float grenadeVX[max_grenades];
	float grenadeVY[max_grenades];
	int grenadeState[max_grenades];
	int grenadeTimer[max_grenades];
	reset_grenades(grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer);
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
	bool warriorDropChecked[max_jump_warriors];

	reset_warriors(warriorSpawned, warriorActive, warriorHealth, warriorOnGround,
		warriorX, warriorY, warriorVelocityY, warriorJumpTimer,
		warriorFacing, warriorAnimFrame, warriorSpawnX, warriorDropChecked, cell_size, hud_height);

	// Spiked crawler data (4 in the level), each one appears when the player reaches its screen
	int crawlerSpawnFrame[max_crawlers] = { 1, 2, 4, 5 };
	bool crawlerSpawned[max_crawlers];
	bool crawlerActive[max_crawlers];
	int crawlerHealth[max_crawlers];
	bool crawlerOnGround[max_crawlers];
	float crawlerX[max_crawlers];
	float crawlerY[max_crawlers];
	float crawlerVelocityY[max_crawlers];
	int crawlerDir[max_crawlers];
	int crawlerAnimFrame[max_crawlers];
	int crawlerAnimTick[max_crawlers];
	bool crawlerDropChecked[max_crawlers];
	reset_crawlers(crawlerSpawned, crawlerActive, crawlerHealth, crawlerOnGround, crawlerX, crawlerY,
		crawlerVelocityY, crawlerDir, crawlerAnimFrame, crawlerAnimTick, crawlerDropChecked);

	// Flying insect data (6 in the level), they appear one after the other as the player goes through the screens
	int flySpawnFrame[max_flies] = { 1, 2, 2, 3, 4, 5 };
	bool flySpawned[max_flies];
	bool flyActive[max_flies];
	int flyHealth[max_flies];
	float flyX[max_flies];
	float flyY[max_flies];
	float flyBaseY[max_flies];
	float flyMinX[max_flies];
	float flyMaxX[max_flies];
	int flyDir[max_flies];
	int flyTimer[max_flies];
	int flyAnimFrame[max_flies];
	int flyAnimTick[max_flies];
	reset_flies(flySpawned, flyActive, flyHealth, flyX, flyY, flyBaseY, flyMinX, flyMaxX,
		flyDir, flyTimer, flyAnimFrame, flyAnimTick);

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

	// Spiked crawler pictures (2 frames) and flying insect pictures (2 frames), every one is 64 x 64
	Texture crawlerTexture1;
	Texture crawlerTexture2;
	Sprite crawlerSprite1;
	Sprite crawlerSprite2;
	if (!crawlerTexture1.loadFromFile("Data/crawler_1.png") ||
		!crawlerTexture2.loadFromFile("Data/crawler_2.png"))
	{
		cerr << "Failed to load spiked crawler images." << endl;
		return 1;
	}
	crawlerSprite1.setTexture(crawlerTexture1);
	crawlerSprite2.setTexture(crawlerTexture2);

	Texture flyTexture1;
	Texture flyTexture2;
	Sprite flySprite1;
	Sprite flySprite2;
	if (!flyTexture1.loadFromFile("Data/fly_1.png") ||
		!flyTexture2.loadFromFile("Data/fly_2.png"))
	{
		cerr << "Failed to load flying insect images." << endl;
		return 1;
	}
	flySprite1.setTexture(flyTexture1);
	flySprite2.setTexture(flyTexture2);

	// Powerup pictures, every one is 64 x 64, done by fateh
	// 0 = ammo drop, 1 = health regeneration, 2 = time dilation, 3 = double jump
	Texture powerupTex[4];
	Sprite powerupSprite[4];
	const char* powerupFiles[4] = { "Data/powerup_ammo_drop.png", "Data/powerup_health_regen.png",
		"Data/powerup_time_dilation.png", "Data/powerup_double_jump.png" };
	for (int i = 0; i < 4; i++)
	{
		if (!powerupTex[i].loadFromFile(powerupFiles[i]))
		{
			cerr << "Failed to load " << powerupFiles[i] << "." << endl;
			return 1;
		}
		powerupSprite[i].setTexture(powerupTex[i]);
	}

	// Text next to the effect icons, done by fateh
	Text effectText[4];
	for (int i = 0; i < 4; i++)
	{
		effectText[i].setFont(hudFont);
		effectText[i].setCharacterSize(22);
		effectText[i].setFillColor(Color::White);
	}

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
		else if (want_jump && !w_was_down && !onGround && has_double_jump && !double_jump_used)
		{
			// Double jump: a new press of W in the air, the jump starts from zero speed and is not added to the fall, done by fateh
			velocityY = double_jump_power;
			double_jump_used = true;
			crouch_held = 0;
			anim_state = 1;
			frame_index = 5;
			frame_tick = 0;
		}
		w_was_down = want_jump;

		window.clear();
		player_gravity(lvl, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y, cell_size, hud_height, PlayerHeight, PlayerWidth, height, width);
		if (onGround)
		{
			double_jump_used = false;
		}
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
			hurt_player(health, damage_quarters, shield_timer, 1);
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
			// The new life gets full health plus the extra health that was carried over, done by fateh
			health = max_health + stored_health;
			stored_health = 0;
			damage_quarters = 0;
			shield_timer = 0;
			time_dilation_timer = 0;
			damage_boost_timer = 0;
			has_double_jump = false;
			double_jump_used = false;
			health_spawn_timer = 0;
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
			reset_warriors(warriorSpawned, warriorActive, warriorHealth, warriorOnGround,
				warriorX, warriorY, warriorVelocityY, warriorJumpTimer,
				warriorFacing, warriorAnimFrame, warriorSpawnX, warriorDropChecked, cell_size, hud_height);
			reset_crawlers(crawlerSpawned, crawlerActive, crawlerHealth, crawlerOnGround, crawlerX, crawlerY,
				crawlerVelocityY, crawlerDir, crawlerAnimFrame, crawlerAnimTick, crawlerDropChecked);
			reset_flies(flySpawned, flyActive, flyHealth, flyX, flyY, flyBaseY, flyMinX, flyMaxX,
				flyDir, flyTimer, flyAnimFrame, flyAnimTick);
			q_was_down = Keyboard::isKeyPressed(Keyboard::Q);

			reset_bullets(bulletX, bulletY, bulletStartX, bulletDir, bulletActive);
			reset_grenades(grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer);
			clear_powerups(powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
			place_level_powerups(cell_size, hud_height, powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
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
		// Time dilation: the enemies, bullets and grenades are only updated every second frame, so they move at 50% speed, done by fateh
		game_frame++;
		random_state++;
		bool world_updates_now = true;
		if (time_dilation_timer > 0 && game_frame % 2 == 1)
		{
			world_updates_now = false;
		}

		if (world_updates_now)
		{
			update_jump_warriors(lvl, crumbling_block_timers, warriorSpawnFrame,
				warriorSpawned, warriorActive, warriorHealth, warriorOnGround, warriorX, warriorY, warriorVelocityY,
				warriorJumpTimer, warriorFacing, warriorAnimFrame,
				damage_cooldown, health, damage_quarters, shield_timer, player_x, player_y,
				PlayerWidth, PlayerHeight, current_frame,
				cell_size, hud_height, height, width);

			update_crawlers(lvl, crawlerSpawnFrame, crawlerSpawned, crawlerActive, crawlerHealth,
				crawlerOnGround, crawlerX, crawlerY, crawlerVelocityY, crawlerDir, crawlerAnimFrame, crawlerAnimTick,
				damage_cooldown, health, damage_quarters, shield_timer, player_x, player_y,
				PlayerWidth, PlayerHeight, current_frame, random_state, frame_width, level_pixel_width,
				cell_size, hud_height, height, width);

			update_flies(flySpawnFrame, flySpawned, flyActive, flyHealth, flyX, flyY, flyBaseY, flyMinX, flyMaxX,
				flyDir, flyTimer, flyAnimFrame, flyAnimTick,
				damage_cooldown, health, damage_quarters, shield_timer, player_x, player_y,
				PlayerWidth, PlayerHeight, current_frame, random_state, frame_width, level_pixel_width);
		}

		// Killed spiked crawlers may drop the ammo / damage boost pickup, a health pickup appears every 25 seconds
		check_crawler_drops(crawlerSpawned, crawlerActive, crawlerHealth, crawlerDropChecked, crawlerX, crawlerY,
			random_state, powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);

		health_spawn_timer++;
		if (health_spawn_timer >= health_pickup_interval)
		{
			if (spawn_random_health_pickup(lvl, random_state, current_frame, frame_width, cell_size, hud_height,
				height, width, powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive))
			{
				health_spawn_timer = 0;
			}
		}

		update_powerups(lvl, powerupX, powerupY, powerupVY, powerupLife, powerupActive,
			cell_size, hud_height, height, width);

		// Picking up powerups, every type has its own effect, done by fateh
		int picked = collect_powerup(player_x, player_y, PlayerWidth, PlayerHeight,
			powerupType, powerupX, powerupY, powerupActive);
		while (picked != -1)
		{
			switch (picked)
			{
			case powerup_ammo:
				// Extra ammo or a temporary damage boost for the magnum, done by fateh
				if (random_number(random_state, 2) == 0)
				{
					magnum_ammo = magnum_ammo + ammo_pickup_amount;
				}
				else
				{
					damage_boost_timer = damage_boost_frames;
				}
				break;

			case powerup_health:
				// Heal, 75% less damage for 4 seconds, extra health is carried over, done by fateh
				give_health(health, stored_health, health_pickup_amount);
				shield_timer = shield_frames;
				break;

			case powerup_time:
				time_dilation_timer = time_dilation_frames;
				break;

			case powerup_jump:
				has_double_jump = true;
				break;
			}

			picked = collect_powerup(player_x, player_y, PlayerWidth, PlayerHeight,
				powerupType, powerupX, powerupY, powerupActive);
		}
		show_jump(onGround, frame_index);
		display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, steelTexture, steelSprite,
			crumblingSprite, height, width, cell_size, hud_height, camera_x);

		// Count down the hurt timer, done by fateh
		if (damage_cooldown > 0)
		{
			damage_cooldown--;
		}

		// Count down the powerup effects, done by fateh
		if (shield_timer > 0)
		{
			shield_timer--;
		}
		if (time_dilation_timer > 0)
		{
			time_dilation_timer--;
		}
		if (damage_boost_timer > 0)
		{
			damage_boost_timer--;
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

					// When the grenades are finished go to the whip, done by fateh
					if (grenades_left == 0)
					{
						current_weapon = 0;
					}
				}
			}
		}

		if (whip_timer > 0 && !whip_hit_this_swing)
		{
			const float whip_range = cell_size / 2.0f;
			// Only the side the player was facing when the swing started can be hit, done by fateh
			float whip_left = player_x;
			if (whip_dir == -1)
			{
				whip_left = player_x - whip_range;
			}
			float whip_width = PlayerWidth + whip_range;
			for (int enemy = 0; enemy < max_jump_warriors; enemy++)
			{
				float warrior_left = warriorX[enemy];
				if (warriorActive[enemy] &&
					rectangles_overlap(whip_left, player_y, whip_width, PlayerHeight,
						warrior_left, warriorY[enemy], warrior_width, warrior_height))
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

			// The whip can also hit one spiked crawler or one flying insect, in the air as well
			if (!whip_hit_this_swing &&
				damage_first_enemy_in_group(max_crawlers, crawlerActive, crawlerHealth, crawlerX, crawlerY,
					crawler_width, crawler_height, whip_left, player_y, whip_width, PlayerHeight, whip_damage))
			{
				whip_hit_this_swing = true;
			}
			if (!whip_hit_this_swing &&
				damage_first_enemy_in_group(max_flies, flyActive, flyHealth, flyX, flyY,
					fly_width, fly_height, whip_left, player_y, whip_width, PlayerHeight, whip_damage))
			{
				whip_hit_this_swing = true;
			}
		}

		// Move the bullets and the grenades, done by fateh
		// The damage boost doubles the magnum damage, done by fateh
		int current_magnum_damage = magnum_damage;
		if (damage_boost_timer > 0)
		{
			current_magnum_damage = magnum_damage * 2;
		}

		if (world_updates_now)
		{
			update_bullets(lvl, bulletX, bulletY, bulletStartX, bulletDir, bulletActive,
				bullet_speed, bulletTex, warriorActive, warriorHealth, warriorX, warriorY,
				crawlerActive, crawlerHealth, crawlerX, crawlerY, flyActive, flyHealth, flyX, flyY,
				current_magnum_damage, cell_size, hud_height, height, width, camera_x);
			update_grenades(lvl, grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer,
				warriorActive, warriorHealth, warriorX, warriorY,
				crawlerActive, crawlerHealth, crawlerX, crawlerY, flyActive, flyHealth, flyX, flyY,
				explosionTex, grenade_damage, cell_size, hud_height, height, width);
		}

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

		// Powerups are drawn behind the player, done by fateh
		draw_powerups(window, powerupSprite, powerupType, powerupX, powerupY, powerupLife, powerupActive, camera_x);

		PlayerSprite.setTexture(spriteFrames[draw_index]);
		int sprite_width = spriteFrames[draw_index].getSize().x;
		int sprite_origin_y = get_sprite_feet_y(draw_index);
		PlayerSprite.setScale(draw_dir * base_scale_x, base_scale_y);
		PlayerSprite.setPosition(
			player_x + PlayerWidth / 2.0f - camera_x -
				(sprite_width / 2.0f) * draw_dir * base_scale_x,
			player_y + PlayerHeight - sprite_origin_y * base_scale_y);
		window.draw(PlayerSprite);

		draw_jump_warriors(window, warriorSprite1, warriorSprite2,
			warriorActive, warriorX, warriorY, warriorAnimFrame,
			warriorFacing, camera_x);

		draw_crawlers(window, crawlerSprite1, crawlerSprite2,
			crawlerActive, crawlerX, crawlerY, crawlerAnimFrame, crawlerDir, camera_x);
		draw_flies(window, flySprite1, flySprite2,
			flyActive, flyX, flyY, flyAnimFrame, flyDir, camera_x);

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

		draw_effect_hud(window, powerupSprite, effectText, time_dilation_timer, shield_timer,
			damage_boost_timer, has_double_jump, hud_height);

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