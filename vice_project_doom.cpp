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

// Configurable sprite indices (0..13 correspond to Data/sprite_01.png .. Data/sprite_14.png)
const int LEOPARD_SPRITE_A = 0;
const int LEOPARD_SPRITE_B = 1;
const int SHOOTER_SPRITE_A = 2;
const int SHOOTER_SPRITE_B = 3;
const int TRIBAL_SPRITE_A = 4;
const int TRIBAL_SPRITE_B = 5;

const int NUM_LEOPARDS = 10;
const int NUM_GREEN_SHOOTERS = 4;
const int NUM_TRIBAL_WARRIORS = 8;

bool rectangles_overlap(float x1, float y1, float w1, float h1,
	float x2, float y2, float w2, float h2)
{
	return x1 < x2 + w2 &&
		x1 + w1 > x2 &&
		y1 < y2 + h2 &&
		y1 + h1 > y2;
}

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

void decrement_game_timer(int& seconds_left, Clock& game_clock)
{
	if (seconds_left <= 0) return;

	if (game_clock.getElapsedTime().asSeconds() >= 1.0f)
	{
		int elapsed_seconds = static_cast<int>(game_clock.getElapsedTime().asSeconds());
		game_clock.restart();
		seconds_left -= elapsed_seconds;
		if (seconds_left < 0)
		{
			seconds_left = 0;
		}
	}
}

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

void load_enemy_sprite_pack(Texture enemyPack[14], Texture& fallbackTex)
{
	const char* paths[14] = {
		"Data/sprite_01.png", "Data/sprite_02.png", "Data/sprite_03.png", "Data/sprite_04.png",
		"Data/sprite_05.png", "Data/sprite_06.png", "Data/sprite_07.png", "Data/sprite_08.png",
		"Data/sprite_09.png", "Data/sprite_10.png", "Data/sprite_11.png", "Data/sprite_12.png",
		"Data/sprite_13.png", "Data/sprite_14.png"
	};

	for (int i = 0; i < 14; i++)
	{
		if (!enemyPack[i].loadFromFile(paths[i]))
		{
			enemyPack[i] = fallbackTex;
		}
	}
}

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

void show_jump(bool onGround, bool onLadder, int& frame_index)
{
	if (!onGround && !onLadder)
	{
		frame_index = 5;
	}
}

int get_sprite_feet_y(int draw_index)
{
	switch (draw_index)
	{
	case 2:
	case 3:
	case 4:
	case 5:
		return 31;
	case 35:
		return 27;
	case 36:
		return 28;
	case 37:
		return 31;
	case 38:
		return 32;
	case 39:
		return 29;
	case 45:
	case 56:
	case 57:
		return 27;
	case 58:
	case 59:
		return 27;
	case 8:
	case 9:
	case 46:
		return 27;
	case 10:
	case 11:
	case 12:
		return 28;
	case 7:
		return 26;
	case 47:
	case 48:
	case 49:
		return 31;
	case 44:
		return 32;
	case 55:
		return 27;
	default:
		return 32;
	}
}

bool is_block(float x, float y, int cell_size, int height, int width, char** lvl)
{
	if (x < 0 || y < 0) return true;

	int col = (int)x / cell_size;
	int row = (int)y / cell_size;
	if (row < 0 || row >= height || col < 0 || col >= width) return false;

	return (lvl[row][col] == '#' || lvl[row][col] == 'S' ||
		lvl[row][col] == 'T' || lvl[row][col] == 'C');
}

bool is_ladder_tile(char tile)
{
	return (tile == 'U' || tile == 'D' || tile == 'L' || tile == 'M');
}

bool touching_ladder(char** lvl, float player_x, float player_y, int player_width, int player_height,
	int cell_size, int hud_height, int height, int width, char& ladder_type_out)
{
	ladder_type_out = ' ';
	float sample_x[3] = {
		player_x + 8.0f,
		player_x + player_width * 0.5f,
		player_x + player_width - 8.0f
	};
	float sample_y[3] = {
		player_y + 10.0f - hud_height,
		player_y + player_height * 0.5f - hud_height,
		player_y + player_height - 4.0f - hud_height
	};

	for (int iy = 0; iy < 3; iy++)
	{
		if (sample_y[iy] < 0) continue;
		int row = static_cast<int>(sample_y[iy]) / cell_size;
		if (row < 0 || row >= height) continue;

		for (int ix = 0; ix < 3; ix++)
		{
			if (sample_x[ix] < 0) continue;
			int col = static_cast<int>(sample_x[ix]) / cell_size;
			if (col >= 0 && col < width && is_ladder_tile(lvl[row][col]))
			{
				ladder_type_out = lvl[row][col];
				return true;
			}
		}
	}
	return false;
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
			timers[timer_index] = 30;
		}
	}
}

bool player_hits_block(char** lvl, float player_x, float player_y, int cell_size, int hud_height,
	int player_height, int player_width, int height, int width)
{
	float left_x = player_x + 1;
	float right_x = player_x + player_width - 1;
	float top_y = player_y + 1 - hud_height;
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

void display_level(RenderWindow& window, char** lvl, Sprite& bgSprite,
	Sprite& containerSprite, Sprite& steelSprite, Sprite& crumblingSprite, Sprite& ladderSprite,
	const int height, const int width, const int cell_size, const int hud_height, float camera_x)
{
	window.draw(bgSprite);

	for (int i = 0; i < height; i += 1)
	{
		for (int j = 0; j < width; j += 1)
		{
			float draw_x = j * cell_size - camera_x;
			float draw_y = i * cell_size + hud_height;
			if (draw_x + cell_size < 0 || draw_x > screen_x) continue;

			if (is_ladder_tile(lvl[i][j]))
			{
				ladderSprite.setPosition(draw_x, draw_y);
				window.draw(ladderSprite);
			}
			if (lvl[i][j] == '#')
			{
				containerSprite.setPosition(draw_x, draw_y);
				window.draw(containerSprite);
			}
			else if (lvl[i][j] == 'S')
			{
				steelSprite.setPosition(draw_x, draw_y);
				window.draw(steelSprite);
			}
			else if (lvl[i][j] == 'T' || lvl[i][j] == 'C')
			{
				crumblingSprite.setPosition(draw_x, draw_y);
				window.draw(crumblingSprite);
			}
		}
	}
}

void place_level1_map(char** lvl, int width)
{
	for (int col = 0; col < width; col++) lvl[11][col] = 'S';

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

	lvl[11][14] = 'S';
	lvl[11][15] = 'S';
	lvl[11][16] = 'S';
	lvl[10][15] = 'S';
	lvl[10][16] = 'S';

	lvl[11][29] = 'S';
	lvl[11][30] = 'S';
	lvl[10][30] = 'S';
	lvl[11][31] = 'S';
	lvl[10][31] = 'S';
	lvl[9][31] = 'T';
	lvl[11][32] = 'S';
	lvl[10][32] = 'S';
	lvl[9][32] = 'T';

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

	for (int r = 7; r <= 11; r++)
	{
		lvl[r][104] = 'U';
	}
}

void place_level2_map(char** lvl, int width)
{
	// Variable-height port deck, containers ('#'), steel ('S'), crumbling ('T'), and mesh ladders ('M'/'U'/'D')
	for (int col = 0; col < width; col++)
	{
		lvl[11][col] = '#';
	}

	for (int s = 0; s < 8; s++)
	{
		int base_col = (s * 1136) / 64;

		// Lower deck gaps & crumbling hurdles
		if (base_col + 4 < width) lvl[11][base_col + 4] = ' ';
		if (base_col + 5 < width) lvl[11][base_col + 5] = ' ';
		if (base_col + 9 < width) lvl[11][base_col + 9] = 'T';
		if (base_col + 10 < width) lvl[11][base_col + 10] = 'T';
		if (base_col + 13 < width) lvl[11][base_col + 13] = ' ';
		if (base_col + 15 < width) lvl[11][base_col + 15] = 'T';

		// Variable-height container stacks and steel platforms
		for (int c = 2; c <= 4; c++)
		{
			if (base_col + c < width)
			{
				lvl[10][base_col + c] = '#';
				lvl[9][base_col + c] = '#';
			}
		}
		for (int c = 7; c <= 9; c++)
		{
			if (base_col + c < width)
			{
				lvl[10][base_col + c] = 'S';
				lvl[8][base_col + c] = '#';
			}
		}
		for (int c = 11; c <= 13; c++)
		{
			if (base_col + c < width)
			{
				lvl[10][base_col + c] = 'S';
				lvl[7][base_col + c] = '#';
			}
		}
		if (base_col + 14 < width)
		{
			lvl[10][base_col + 14] = '#';
			lvl[9][base_col + 14] = 'T';
		}

		// Central port mesh tower ('M')
		if (base_col + 6 < width)
		{
			for (int r = 7; r <= 11; r++)
			{
				lvl[r][base_col + 6] = 'M';
			}
		}

		// Return ladder ('D') on left side of screens 1..7 to go back to current_frame - 1
		if (s > 0 && base_col + 1 < width)
		{
			for (int r = 7; r <= 11; r++)
			{
				lvl[r][base_col + 1] = 'D';
			}
		}

		// Exit ladder ('U') on right side of screens 0..6 to advance to current_frame + 1
		if (s < 7 && base_col + 16 < width)
		{
			for (int r = 7; r <= 11; r++)
			{
				lvl[r][base_col + 16] = 'U';
			}
		}
	}
}

void reset_level_map(char** lvl, int timers[], int height, int width, int level_num)
{
	for (int row = 0; row < height; row++)
	{
		for (int col = 0; col < width; col++)
		{
			lvl[row][col] = ' ';
			timers[row * width + col] = 0;
		}
	}
	if (level_num == 1)
	{
		place_level1_map(lvl, width);
	}
	else
	{
		place_level2_map(lvl, width);
	}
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

bool damage_first_enemy_in_group(int count, bool active[], int health[], float x[], float y[],
	float enemy_w, float enemy_h, float hit_x, float hit_y, float hit_w, float hit_h,
	int damage, int kill_points, int& score)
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
				score += kill_points;
			}
			return true;
		}
	}
	return false;
}

void explode_on_group(int count, bool active[], int health[], float x[], float y[],
	float enemy_w, float enemy_h, float blast_x, float blast_y, float blast_w, float blast_h,
	int& remaining_damage, int kill_points, int& score)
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
				score += kill_points;
			}
		}
	}
}

void spawn_bullet(float bulletX[], float bulletY[], float bulletStartX[], int bulletDir[], bool bulletActive[], float x, float y, int dir)
{
	for (int i = 0; i < 10; i++)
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

void update_bullets(char** lvl, float bulletX[], float bulletY[], float bulletStartX[], int bulletDir[], bool bulletActive[],
	float bullet_speed, Texture& bulletTex, bool warriorActive[], int warriorHealth[],
	float warriorX[], float warriorY[],
	bool crawlerActive[], int crawlerHealth[], float crawlerX[], float crawlerY[],
	bool flyActive[], int flyHealth[], float flyX[], float flyY[],
	bool shooterActive[], int shooterHealth[], float shooterX[], float shooterY[],
	bool leopardActive[], int leopardHealth[], float leopardX[], float leopardY[],
	bool tribalActive[], int tribalHealth[], float tribalX[], float tribalY[],
	int warrior_damage, int cell_size, int hud_height, int height, int width, float camera_x, int& score)
{
	float bullet_w = (float)bulletTex.getSize().x;
	float bullet_h = (float)bulletTex.getSize().y;
	const float max_bullet_range = 5.0f * cell_size;

	for (int i = 0; i < 10; i++)
	{
		if (bulletActive[i] == true)
		{
			bulletX[i] = bulletX[i] + bulletDir[i] * bullet_speed;

			for (int enemy = 0; enemy < 5; enemy++)
			{
				float warrior_left = warriorX[enemy];
				if (warriorActive[enemy] &&
					rectangles_overlap(bulletX[i], bulletY[i], bullet_w, bullet_h,
						warrior_left, warriorY[enemy], 54, 96))
				{
					warriorHealth[enemy] -= warrior_damage;
					if (warriorHealth[enemy] <= 0)
					{
						warriorHealth[enemy] = 0;
						warriorActive[enemy] = false;
						score += 75;
					}
					bulletActive[i] = false;
					break;
				}
			}

			if (bulletActive[i] &&
				damage_first_enemy_in_group(4, crawlerActive, crawlerHealth, crawlerX, crawlerY,
					60, 64, bulletX[i], bulletY[i], bullet_w, bullet_h, warrior_damage, 50, score))
			{
				bulletActive[i] = false;
			}
			if (bulletActive[i] &&
				damage_first_enemy_in_group(6, flyActive, flyHealth, flyX, flyY,
					66, 44, bulletX[i], bulletY[i], bullet_w, bullet_h, warrior_damage, 75, score))
			{
				bulletActive[i] = false;
			}
			if (bulletActive[i] &&
				damage_first_enemy_in_group(NUM_GREEN_SHOOTERS, shooterActive, shooterHealth, shooterX, shooterY,
					60, 84, bulletX[i], bulletY[i], bullet_w, bullet_h, warrior_damage, 100, score))
			{
				bulletActive[i] = false;
			}
			if (bulletActive[i] &&
				damage_first_enemy_in_group(NUM_LEOPARDS, leopardActive, leopardHealth, leopardX, leopardY,
					64, 48, bulletX[i], bulletY[i], bullet_w, bullet_h, warrior_damage, 90, score))
			{
				bulletActive[i] = false;
			}
			if (bulletActive[i] &&
				damage_first_enemy_in_group(NUM_TRIBAL_WARRIORS, tribalActive, tribalHealth, tribalX, tribalY,
					56, 84, bulletX[i], bulletY[i], bullet_w, bullet_h, warrior_damage, 95, score))
			{
				bulletActive[i] = false;
			}

			if (!bulletActive[i]) continue;

			float front_x = bulletX[i];
			if (bulletDir[i] == 1)
			{
				front_x = bulletX[i] + bullet_w;
			}

			if (is_block(front_x, bulletY[i] + bullet_h / 2 - hud_height, cell_size, height, width, lvl))
			{
				bulletActive[i] = false;
			}

			float bullet_distance = bulletX[i] - bulletStartX[i];
			if (bullet_distance < 0) bullet_distance = -bullet_distance;
			if (bullet_distance >= max_bullet_range)
			{
				bulletActive[i] = false;
			}

			if (bulletX[i] < camera_x - 50 || bulletX[i] > camera_x + screen_x + 50)
			{
				bulletActive[i] = false;
			}
		}
	}
}

void draw_bullets(RenderWindow& window, Sprite& bulletSprite, Texture& bulletTex, float bulletX[], float bulletY[],
	int bulletDir[], bool bulletActive[], float camera_x)
{
	for (int i = 0; i < 10; i++)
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

bool spawn_grenade(float grenadeX[], float grenadeY[], float grenadeVX[], float grenadeVY[], int grenadeState[],
	int grenadeTimer[], float x, float y, int dir)
{
	for (int i = 0; i < 3; i++)
	{
		if (grenadeState[i] == 0)
		{
			grenadeX[i] = x;
			grenadeY[i] = y;
			grenadeVX[i] = 7.0f * dir;
			grenadeVY[i] = -8.0f;
			grenadeState[i] = 1;
			grenadeTimer[i] = 90;
			return true;
		}
	}
	return false;
}

void update_grenades(char** lvl, float grenadeX[], float grenadeY[], float grenadeVX[], float grenadeVY[],
	int grenadeState[], int grenadeTimer[], bool warriorActive[], int warriorHealth[],
	float warriorX[], float warriorY[],
	bool crawlerActive[], int crawlerHealth[], float crawlerX[], float crawlerY[],
	bool flyActive[], int flyHealth[], float flyX[], float flyY[],
	bool shooterActive[], int shooterHealth[], float shooterX[], float shooterY[],
	bool leopardActive[], int leopardHealth[], float leopardX[], float leopardY[],
	bool tribalActive[], int tribalHealth[], float tribalX[], float tribalY[],
	Texture& explosionTex, int grenade_damage,
	int cell_size, int hud_height, int height, int width, int& score)
{
	for (int i = 0; i < 3; i++)
	{
		if (grenadeState[i] == 1)
		{
			grenadeVY[i] = grenadeVY[i] + 0.5f;
			grenadeX[i] = grenadeX[i] + grenadeVX[i];
			grenadeY[i] = grenadeY[i] + grenadeVY[i];
			grenadeTimer[i]--;

			bool hit_block = is_block(grenadeX[i] + 8, grenadeY[i] + 8 - hud_height, cell_size, height, width, lvl);

			if (hit_block || grenadeTimer[i] <= 0)
			{
				grenadeState[i] = 2;
				grenadeTimer[i] = 20;
				float explosion_width = static_cast<float>(explosionTex.getSize().x);
				float explosion_height = static_cast<float>(explosionTex.getSize().y);
				float explosion_left = grenadeX[i] + 8 - explosion_width / 2.0f;
				float explosion_top = grenadeY[i] + 8 - explosion_height / 2.0f;
				int remaining_damage = grenade_damage;

				for (int enemy = 0; enemy < 5 && remaining_damage > 0; enemy++)
				{
					float warrior_left = warriorX[enemy];
					if (warriorActive[enemy] &&
						rectangles_overlap(explosion_left, explosion_top,
							explosion_width, explosion_height,
							warrior_left, warriorY[enemy], 54, 96))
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
							score += 75;
						}
					}
				}

				explode_on_group(4, crawlerActive, crawlerHealth, crawlerX, crawlerY,
					60, 64, explosion_left, explosion_top,
					explosion_width, explosion_height, remaining_damage, 50, score);
				explode_on_group(6, flyActive, flyHealth, flyX, flyY,
					66, 44, explosion_left, explosion_top,
					explosion_width, explosion_height, remaining_damage, 75, score);
				explode_on_group(NUM_GREEN_SHOOTERS, shooterActive, shooterHealth, shooterX, shooterY,
					60, 84, explosion_left, explosion_top,
					explosion_width, explosion_height, remaining_damage, 100, score);
				explode_on_group(NUM_LEOPARDS, leopardActive, leopardHealth, leopardX, leopardY,
					64, 48, explosion_left, explosion_top,
					explosion_width, explosion_height, remaining_damage, 90, score);
				explode_on_group(NUM_TRIBAL_WARRIORS, tribalActive, tribalHealth, tribalX, tribalY,
					56, 84, explosion_left, explosion_top,
					explosion_width, explosion_height, remaining_damage, 95, score);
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

void draw_grenades(RenderWindow& window, Sprite& grenadeSprite, Sprite& explosionSprite, Texture& explosionTex,
	float grenadeX[], float grenadeY[], int grenadeState[], float camera_x)
{
	for (int i = 0; i < 3; i++)
	{
		if (grenadeState[i] == 1)
		{
			grenadeSprite.setPosition(grenadeX[i] - camera_x, grenadeY[i]);
			window.draw(grenadeSprite);
		}
		else if (grenadeState[i] == 2)
		{
			float half_w = explosionTex.getSize().x / 2.0f;
			float half_h = explosionTex.getSize().y / 2.0f;
			explosionSprite.setPosition(grenadeX[i] + 8 - half_w - camera_x, grenadeY[i] + 8 - half_h);
			window.draw(explosionSprite);
		}
	}
}

void player_gravity(char** lvl, float& velocityY, bool& onGround, bool onLadder,
	const float& gravity, float& terminal_Velocity, float& player_x, float& player_y,
	const int cell_size, const int hud_height, int& Pheight, int& Pwidth,
	const int height, const int width)
{
	if (onLadder)
	{
		velocityY = 0;
		onGround = false;
		return;
	}

	player_y += velocityY;
	bool vertical_collision = false;
	onGround = false;

	if (velocityY >= 0)
	{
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

int random_number(unsigned int& state, int limit)
{
	state = state * 1664525u + 1013904223u;
	return static_cast<int>((state >> 16) % static_cast<unsigned int>(limit));
}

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

void give_health(int& health, int amount)
{
	int room = 10 - health;
	if (room < 0)
	{
		room = 0;
	}
	int healed = amount < room ? amount : room;
	health = health + healed;
}

void clear_powerups(int powerupType[], float powerupX[], float powerupY[], float powerupVY[],
	int powerupLife[], bool powerupActive[])
{
	for (int i = 0; i < 24; i++)
	{
		powerupType[i] = 0;
		powerupX[i] = 0;
		powerupY[i] = 0;
		powerupVY[i] = 0;
		powerupLife[i] = 0;
		powerupActive[i] = false;
	}
}

bool spawn_powerup(int type, float x, float y, int life, int powerupType[], float powerupX[],
	float powerupY[], float powerupVY[], int powerupLife[], bool powerupActive[])
{
	for (int i = 0; i < 24; i++)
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

bool drop_from_enemy(float enemy_x, float enemy_y, float enemy_width, float enemy_height,
	unsigned int& random_state, Clock& health_drop_clock,
	int powerupType[], float powerupX[], float powerupY[], float powerupVY[],
	int powerupLife[], bool powerupActive[])
{
	int drop_type;
	bool health_drop_due = health_drop_clock.getElapsedTime().asSeconds() >= 25.0f;
	if (health_drop_due)
	{
		drop_type = 1;
	}
	else
	{
		const int random_drop_types[4] = { 4, 0, 2, 3 };
		drop_type = random_drop_types[random_number(random_state, 4)];
	}

	float drop_x = enemy_x + (enemy_width - 48) / 2.0f;
	if (drop_x < 0)
	{
		drop_x = 0;
	}
	float drop_y = enemy_y + enemy_height - 48;
	int drop_life = drop_type == 1 ? 360 : 600;

	bool spawned = spawn_powerup(drop_type, drop_x, drop_y, drop_life,
		powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
	if (spawned && health_drop_due)
	{
		health_drop_clock.restart();
	}
	return spawned;
}

void check_enemy_drops(int count, bool spawned[], bool active[], int enemy_health[],
	bool drop_checked[], float x[], float y[], float enemy_width, float enemy_height,
	unsigned int& random_state, Clock& health_drop_clock,
	int powerupType[], float powerupX[], float powerupY[], float powerupVY[],
	int powerupLife[], bool powerupActive[])
{
	for (int i = 0; i < count; i++)
	{
		if (spawned[i] && !active[i] && enemy_health[i] <= 0 && !drop_checked[i])
		{
			drop_checked[i] = drop_from_enemy(x[i], y[i], enemy_width, enemy_height, random_state,
				health_drop_clock, powerupType, powerupX, powerupY, powerupVY,
				powerupLife, powerupActive);
		}
	}
}

void place_level_powerups(int cell_size, int hud_height, int powerupType[], float powerupX[],
	float powerupY[], float powerupVY[], int powerupLife[], bool powerupActive[], int level_num)
{
	float floor_y = static_cast<float>(11 * cell_size + hud_height - 48);

	if (level_num == 1)
	{
		spawn_powerup(3, static_cast<float>(24 * cell_size), floor_y, -1,
			powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
		spawn_powerup(2, static_cast<float>(50 * cell_size), floor_y, -1,
			powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
		spawn_powerup(2, static_cast<float>(85 * cell_size), floor_y, -1,
			powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
	}
	else
	{
		spawn_powerup(1, static_cast<float>(18 * cell_size), floor_y, -1,
			powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
		spawn_powerup(0, static_cast<float>(52 * cell_size), floor_y, -1,
			powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
		spawn_powerup(2, static_cast<float>(96 * cell_size), floor_y, -1,
			powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
	}
}

void update_powerups(char** lvl, float powerupX[], float powerupY[], float powerupVY[], int powerupLife[],
	bool powerupActive[], int cell_size, int hud_height, int height, int width)
{
	for (int i = 0; i < 24; i++)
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
		float foot_y = powerupY[i] + 48 + 1 - hud_height;
		float middle_x = powerupX[i] + 48 / 2.0f;

		if (powerupVY[i] >= 0 && foot_y >= 0 && is_block(middle_x, foot_y, cell_size, height, width, lvl))
		{
			int row = static_cast<int>(foot_y) / cell_size;
			powerupY[i] = static_cast<float>(row * cell_size + hud_height - 48);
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

		if (powerupY[i] >= screen_y)
		{
			powerupActive[i] = false;
		}
	}
}

int collect_powerup(float player_x, float player_y, int player_width, int player_height,
	int powerupType[], float powerupX[], float powerupY[], bool powerupActive[])
{
	for (int i = 0; i < 24; i++)
	{
		if (powerupActive[i] &&
			rectangles_overlap(player_x, player_y, static_cast<float>(player_width), static_cast<float>(player_height),
				powerupX[i], powerupY[i], static_cast<float>(48), static_cast<float>(48)))
		{
			powerupActive[i] = false;
			return powerupType[i];
		}
	}
	return -1;
}

void draw_powerups(RenderWindow& window, Sprite powerupSprite[], int powerupType[], float powerupX[],
	float powerupY[], int powerupLife[], bool powerupActive[], float camera_x)
{
	for (int i = 0; i < 24; i++)
	{
		if (!powerupActive[i]) continue;

		if (powerupLife[i] >= 0 && powerupLife[i] < 120 && (powerupLife[i] / 8) % 2 == 0)
		{
			continue;
		}

		int type = powerupType[i];
		powerupSprite[type].setScale(0.75f, 0.75f);
		powerupSprite[type].setPosition(powerupX[i] - camera_x, powerupY[i]);
		window.draw(powerupSprite[type]);
	}
}

void draw_effect_hud(RenderWindow& window, Sprite powerupSprite[], Text effectText[], int time_dilation_timer,
	int shield_timer, int damage_boost_timer, bool has_double_jump, int hud_height)
{
	int effect_icon[4] = { 2, 1, 0, 3 };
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
	for (int i = 0; i < 5; i++)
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
							timers[row * width + col] = 30;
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
			x[i], y[i], 54, 96) &&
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
	for (int i = 0; i < 5; i++)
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

int find_platform_row(char** lvl, int col, int width)
{
	if (col < 0 || col >= width) return -1;

	for (int row = 11; row >= 8; row--)
	{
		if ((lvl[row][col] == 'S' || lvl[row][col] == '#') &&
			lvl[row - 1][col] == ' ' && lvl[row - 2][col] == ' ')
		{
			return row;
		}
	}
	return -1;
}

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

	for (int c = first_col + 2; c < first_col + cols_on_screen - 2 && row == -1; c++)
	{
		col = c;
		row = find_platform_row(lvl, col, width);
	}

	if (row == -1) return false;

	x = static_cast<float>(col * cell_size) + (cell_size - 60) / 2.0f;
	y = static_cast<float>(row * cell_size + hud_height - 64);
	return true;
}

void update_crawlers(char** lvl, int spawn_frame[], bool spawned[], bool active[], int enemy_health[],
	bool on_ground[], float x[], float y[], float velocity_y[], int dir[], int anim_frame[], int anim_tick[],
	int& damage_cooldown, int& health, int& damage_quarters, int shield_timer,
	float player_x, float player_y, const int player_width, const int player_height,
	int current_frame, unsigned int& random_state, int frame_width, float level_width,
	const int cell_size, const int hud_height, const int height, const int width)
{
	for (int i = 0; i < 4; i++)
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

		float next_x = x[i] + dir[i] * 1.5f;
		float front_x = dir[i] == 1 ? next_x + 60 : next_x;
		float front_foot_x = dir[i] == 1 ? next_x + 60 - 2 : next_x + 2;

		bool turn = false;
		if (next_x < 0 || next_x + 60 > level_width)
		{
			turn = true;
		}
		if (is_block(front_x, y[i] + 64 / 2 - hud_height, cell_size, height, width, lvl) ||
			is_block(front_x, y[i] + 64 - 4 - hud_height, cell_size, height, width, lvl))
		{
			turn = true;
		}
		if (on_ground[i] &&
			!is_block(front_foot_x, y[i] + 64 + 1 - hud_height, cell_size, height, width, lvl))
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

		y[i] += velocity_y[i];
		on_ground[i] = false;

		if (velocity_y[i] >= 0)
		{
			float foot_y = y[i] + 64 + 1 - hud_height;
			bool hit_floor =
				is_block(x[i] + 5, foot_y, cell_size, height, width, lvl) ||
				is_block(x[i] + 60 / 2, foot_y, cell_size, height, width, lvl) ||
				is_block(x[i] + 60 - 5, foot_y, cell_size, height, width, lvl);

			if (hit_floor)
			{
				int row = static_cast<int>(foot_y) / cell_size;
				if (row >= 0 && row < height)
				{
					y[i] = static_cast<float>(row * cell_size + hud_height - 64);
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

		anim_tick[i]++;
		if (anim_tick[i] >= 10)
		{
			anim_tick[i] = 0;
			anim_frame[i] = 1 - anim_frame[i];
		}

		if (y[i] + 64 >= screen_y)
		{
			active[i] = false;
			continue;
		}

		if (rectangles_overlap(player_x, player_y, player_width, player_height,
			x[i], y[i], 60, 64) &&
			damage_cooldown == 0)
		{
			hurt_player(health, damage_quarters, shield_timer, 1);
			damage_cooldown = 60;
		}
	}
}

void draw_crawlers(RenderWindow& window, Sprite& sprite1, Sprite& sprite2,
	bool active[], float x[], float y[], int anim_frame[], int dir[], float camera_x)
{
	for (int i = 0; i < 4; i++)
	{
		if (!active[i]) continue;

		Sprite& crawler = anim_frame[i] == 0 ? sprite1 : sprite2;
		crawler.setScale(dir[i] * 1.5f, 1.5f);
		crawler.setPosition(
			x[i] + 60 / 2.0f - camera_x - 33.0f * 1.5f * dir[i],
			y[i] + 64 - 64.0f * 1.5f);
		window.draw(crawler);
	}
}

void update_flies(int spawn_frame[], bool spawned[], bool active[], int enemy_health[],
	float x[], float y[], float base_y[], float min_x[], float max_x[], int dir[], int timer[],
	int anim_frame[], int anim_tick[],
	int& damage_cooldown, int& health, int& damage_quarters, int shield_timer,
	float player_x, float player_y, const int player_width, const int player_height,
	int current_frame, unsigned int& random_state, int frame_width, float level_width)
{
	const float flight_heights[3] = { 490.0f, 570.0f, 650.0f };

	for (int i = 0; i < 6; i++)
	{
		if (!spawned[i] && spawn_frame[i] == current_frame)
		{
			spawned[i] = true;
			active[i] = true;
			enemy_health[i] = 10;

			x[i] = static_cast<float>(current_frame * frame_width + 250 + random_number(random_state, frame_width - 500));
			base_y[i] = flight_heights[random_number(random_state, 3)];
			y[i] = base_y[i];
			dir[i] = random_number(random_state, 2) == 0 ? -1 : 1;
			timer[i] = random_number(random_state, 120);
			anim_frame[i] = 0;
			anim_tick[i] = 0;

			min_x[i] = x[i] - 250;
			if (min_x[i] < 0) min_x[i] = 0;
			max_x[i] = x[i] + 250;
			if (max_x[i] > level_width - 66) max_x[i] = level_width - 66;
		}

		if (!active[i]) continue;

		x[i] += dir[i] * 2.0f;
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

		timer[i]++;
		int phase = timer[i] % 120;
		int up_down = phase < 60 ? phase : 120 - phase;
		y[i] = base_y[i] + (up_down - 30) * 1.2f;

		anim_tick[i]++;
		if (anim_tick[i] >= 8)
		{
			anim_tick[i] = 0;
			anim_frame[i] = 1 - anim_frame[i];
		}

		if (rectangles_overlap(player_x, player_y, player_width, player_height,
			x[i], y[i], 66, 44) &&
			damage_cooldown == 0)
		{
			hurt_player(health, damage_quarters, shield_timer, 1);
			damage_cooldown = 60;
		}
	}
}

void draw_flies(RenderWindow& window, Sprite& sprite1, Sprite& sprite2,
	bool active[], float x[], float y[], int anim_frame[], int dir[], float camera_x)
{
	for (int i = 0; i < 6; i++)
	{
		if (!active[i]) continue;

		Sprite& fly = anim_frame[i] == 0 ? sprite1 : sprite2;
		fly.setScale(dir[i] * 1.5f, 1.5f);
		fly.setPosition(
			x[i] + 66 / 2.0f - camera_x - 33.0f * 1.5f * dir[i],
			y[i] + 44 / 2.0f - 48.0f * 1.5f);
		window.draw(fly);
	}
}

void spawn_shooter_bullet(float eBulletX[], float eBulletY[], float eBulletVX[], bool eBulletActive[],
	float x, float y, float vx)
{
	for (int i = 0; i < 24; i++)
	{
		if (!eBulletActive[i])
		{
			eBulletX[i] = x;
			eBulletY[i] = y;
			eBulletVX[i] = vx;
			eBulletActive[i] = true;
			return;
		}
	}
}

// 4 Green Shooters in Level 2: stationed on platforms firing low bolts across the screen
void reset_shooters(int shooterSpawnFrame[], float shooterSpawnX[],
	bool shooterSpawned[], bool shooterActive[], int shooterHealth[],
	float shooterX[], float shooterY[], int shooterDir[], int shooterCooldown[],
	int shooterAnimFrame[], int shooterAnimTick[],
	float eBulletX[], float eBulletY[], float eBulletVX[], bool eBulletActive[],
	int cell_size, int hud_height)
{
	const int frames[NUM_GREEN_SHOOTERS] = { 1, 3, 5, 7 };
	for (int i = 0; i < NUM_GREEN_SHOOTERS; i++)
	{
		shooterSpawnFrame[i] = frames[i];
		shooterSpawnX[i] = static_cast<float>(frames[i] * 1136 + 520);
		shooterSpawned[i] = false;
		shooterActive[i] = false;
		shooterHealth[i] = 15;
		shooterX[i] = shooterSpawnX[i];
		shooterY[i] = static_cast<float>(11 * cell_size + hud_height - 84);
		shooterDir[i] = -1;
		shooterCooldown[i] = 55 + i * 15;
		shooterAnimFrame[i] = 0;
		shooterAnimTick[i] = 0;
	}
	for (int b = 0; b < 24; b++)
	{
		eBulletX[b] = 0;
		eBulletY[b] = 0;
		eBulletVX[b] = 0;
		eBulletActive[b] = false;
	}
}

void update_shooters(char** lvl, int shooterSpawnFrame[], float shooterSpawnX[],
	bool shooterSpawned[], bool shooterActive[], int shooterHealth[],
	float shooterX[], float shooterY[], int shooterDir[], int shooterCooldown[],
	int shooterAnimFrame[], int shooterAnimTick[],
	float eBulletX[], float eBulletY[], float eBulletVX[], bool eBulletActive[],
	int& damage_cooldown, int& health, int& damage_quarters, int shield_timer,
	float player_x, float player_y, int player_width, int player_height,
	int current_frame, int cell_size, int hud_height, int height, int width, float camera_x)
{
	for (int i = 0; i < NUM_GREEN_SHOOTERS; i++)
	{
		if (!shooterSpawned[i] && shooterSpawnFrame[i] == current_frame)
		{
			shooterSpawned[i] = true;
			shooterActive[i] = true;
			shooterHealth[i] = 15;
			shooterX[i] = shooterSpawnX[i];
			shooterY[i] = static_cast<float>(11 * cell_size + hud_height - 84);
			shooterCooldown[i] = 45;
			shooterAnimFrame[i] = 0;
			shooterAnimTick[i] = 0;
		}

		if (!shooterActive[i]) continue;

		shooterDir[i] = (player_x < shooterX[i]) ? -1 : 1;

		shooterAnimTick[i]++;
		if (shooterAnimTick[i] >= 12)
		{
			shooterAnimTick[i] = 0;
			shooterAnimFrame[i] = 1 - shooterAnimFrame[i];
		}

		if (shooterCooldown[i] > 0)
		{
			shooterCooldown[i]--;
		}
		else
		{
			float bx = (shooterDir[i] == -1) ? (shooterX[i] - 12.0f) : (shooterX[i] + 60.0f);
			float by = shooterY[i] + 54.0f; // Low bolt for player to jump over
			spawn_shooter_bullet(eBulletX, eBulletY, eBulletVX, eBulletActive, bx, by, shooterDir[i] * 6.5f);
			shooterCooldown[i] = 90;
		}

		if (rectangles_overlap(player_x, player_y, static_cast<float>(player_width), static_cast<float>(player_height),
			shooterX[i], shooterY[i], 60.0f, 84.0f) && damage_cooldown == 0)
		{
			hurt_player(health, damage_quarters, shield_timer, 1);
			damage_cooldown = 60;
		}
	}

	for (int b = 0; b < 24; b++)
	{
		if (!eBulletActive[b]) continue;

		eBulletX[b] += eBulletVX[b];
		if (eBulletX[b] < camera_x - 40 || eBulletX[b] > camera_x + screen_x + 40)
		{
			eBulletActive[b] = false;
			continue;
		}
		if (is_block(eBulletX[b] + 6.0f, eBulletY[b] + 6.0f - hud_height, cell_size, height, width, lvl))
		{
			eBulletActive[b] = false;
			continue;
		}
		if (rectangles_overlap(player_x, player_y, static_cast<float>(player_width), static_cast<float>(player_height),
			eBulletX[b], eBulletY[b], 14.0f, 10.0f))
		{
			eBulletActive[b] = false;
			if (damage_cooldown == 0)
			{
				hurt_player(health, damage_quarters, shield_timer, 1);
				damage_cooldown = 60;
			}
		}
	}
}

void draw_shooters(RenderWindow& window, Sprite& spriteA, Sprite& spriteB, Sprite& eBulletSprite,
	bool shooterActive[], float shooterX[], float shooterY[], int shooterDir[], int shooterAnimFrame[],
	float eBulletX[], float eBulletY[], float eBulletVX[], bool eBulletActive[], float camera_x)
{
	for (int i = 0; i < NUM_GREEN_SHOOTERS; i++)
	{
		if (!shooterActive[i]) continue;
		Sprite& spr = (shooterAnimFrame[i] == 0) ? spriteA : spriteB;
		spr.setScale(shooterDir[i] * 1.5f, 1.5f);
		spr.setPosition(
			shooterX[i] + 30.0f - camera_x - 20.0f * 1.5f * shooterDir[i],
			shooterY[i]);
		window.draw(spr);
	}

	for (int b = 0; b < 24; b++)
	{
		if (!eBulletActive[b]) continue;
		if (eBulletVX[b] >= 0)
		{
			eBulletSprite.setScale(1.0f, 1.0f);
			eBulletSprite.setPosition(eBulletX[b] - camera_x, eBulletY[b]);
		}
		else
		{
			eBulletSprite.setScale(-1.0f, 1.0f);
			eBulletSprite.setPosition(eBulletX[b] + 14.0f - camera_x, eBulletY[b]);
		}
		window.draw(eBulletSprite);
	}
}

// 10 Leopards in Level 2: fast low-profile predators that sprint and leap within range
void reset_leopards(int leopardSpawnFrame[], float leopardSpawnX[],
	bool leopardSpawned[], bool leopardActive[], int leopardHealth[], bool leopardOnGround[],
	float leopardX[], float leopardY[], float leopardVY[], int leopardDir[],
	int leopardAnimFrame[], int leopardAnimTick[],
	int cell_size, int hud_height)
{
	const int frames[NUM_LEOPARDS] = { 0, 1, 1, 2, 3, 4, 4, 5, 6, 7 };
	const float offsets[NUM_LEOPARDS] = { 620.0f, 380.0f, 840.0f, 680.0f, 540.0f, 360.0f, 820.0f, 640.0f, 520.0f, 700.0f };
	for (int i = 0; i < NUM_LEOPARDS; i++)
	{
		leopardSpawnFrame[i] = frames[i];
		leopardSpawnX[i] = static_cast<float>(frames[i] * 1136) + offsets[i];
		leopardSpawned[i] = false;
		leopardActive[i] = false;
		leopardHealth[i] = 10;
		leopardOnGround[i] = false;
		leopardX[i] = leopardSpawnX[i];
		leopardY[i] = static_cast<float>(11 * cell_size + hud_height - 48);
		leopardVY[i] = 0;
		leopardDir[i] = -1;
		leopardAnimFrame[i] = 0;
		leopardAnimTick[i] = 0;
	}
}

void update_leopards(char** lvl, int leopardSpawnFrame[], float leopardSpawnX[],
	bool leopardSpawned[], bool leopardActive[], int leopardHealth[], bool leopardOnGround[],
	float leopardX[], float leopardY[], float leopardVY[], int leopardDir[],
	int leopardAnimFrame[], int leopardAnimTick[],
	int& damage_cooldown, int& health, int& damage_quarters, int shield_timer,
	float player_x, float player_y, int player_width, int player_height,
	int current_frame, int cell_size, int hud_height, int height, int width)
{
	for (int i = 0; i < NUM_LEOPARDS; i++)
	{
		if (!leopardSpawned[i] && leopardSpawnFrame[i] == current_frame)
		{
			leopardSpawned[i] = true;
			leopardActive[i] = true;
			leopardHealth[i] = 10;
			leopardOnGround[i] = false;
			leopardX[i] = leopardSpawnX[i];
			leopardY[i] = static_cast<float>(10 * cell_size + hud_height - 48);
			leopardVY[i] = 0;
			leopardAnimFrame[i] = 0;
			leopardAnimTick[i] = 0;
		}

		if (!leopardActive[i]) continue;

		float dx = player_x - leopardX[i];
		leopardDir[i] = (dx < 0) ? -1 : 1;
		float abs_dx = dx < 0 ? -dx : dx;

		leopardX[i] += leopardDir[i] * 3.8f;

		if (leopardOnGround[i] && abs_dx < 260.0f && player_y <= leopardY[i] + 20.0f)
		{
			leopardVY[i] = -13.5f;
			leopardOnGround[i] = false;
		}

		leopardY[i] += leopardVY[i];
		leopardOnGround[i] = false;
		bool hit_floor = false;
		if (leopardVY[i] >= 0)
		{
			float foot_y = leopardY[i] + 48.0f + 1.0f - hud_height;
			hit_floor =
				is_block(leopardX[i] + 6, foot_y, cell_size, height, width, lvl) ||
				is_block(leopardX[i] + 32, foot_y, cell_size, height, width, lvl) ||
				is_block(leopardX[i] + 58, foot_y, cell_size, height, width, lvl);
			if (hit_floor)
			{
				int row = static_cast<int>(foot_y) / cell_size;
				if (row >= 0 && row < height)
				{
					leopardY[i] = static_cast<float>(row * cell_size + hud_height - 48);
					leopardVY[i] = 0;
					leopardOnGround[i] = true;
				}
			}
		}
		if (!hit_floor)
		{
			leopardVY[i] += 1.0f;
			if (leopardVY[i] > 18.0f) leopardVY[i] = 18.0f;
		}

		leopardAnimTick[i]++;
		if (leopardAnimTick[i] >= 7)
		{
			leopardAnimTick[i] = 0;
			leopardAnimFrame[i] = 1 - leopardAnimFrame[i];
		}

		if (leopardY[i] + 48 >= screen_y)
		{
			leopardActive[i] = false;
			continue;
		}

		if (rectangles_overlap(player_x, player_y, static_cast<float>(player_width), static_cast<float>(player_height),
			leopardX[i], leopardY[i], 64.0f, 48.0f) && damage_cooldown == 0)
		{
			hurt_player(health, damage_quarters, shield_timer, 1);
			damage_cooldown = 60;
		}
	}
}

void draw_leopards(RenderWindow& window, Sprite& spriteA, Sprite& spriteB,
	bool leopardActive[], float leopardX[], float leopardY[], int leopardDir[], int leopardAnimFrame[], float camera_x)
{
	for (int i = 0; i < NUM_LEOPARDS; i++)
	{
		if (!leopardActive[i]) continue;
		Sprite& spr = (leopardAnimFrame[i] == 0) ? spriteA : spriteB;
		spr.setScale(leopardDir[i] * 1.2f, 1.2f);
		spr.setPosition(
			leopardX[i] + 32.0f - camera_x - 32.0f * 1.2f * leopardDir[i],
			leopardY[i]);
		window.draw(spr);
	}
}

// 8 Tribal Warriors in Level 2: patrol variable-height container/steel platforms and advance toward player
void reset_tribal_warriors(int tribalSpawnFrame[], float tribalSpawnX[],
	bool tribalSpawned[], bool tribalActive[], int tribalHealth[], bool tribalOnGround[],
	float tribalX[], float tribalY[], float tribalVY[], int tribalDir[],
	int tribalAnimFrame[], int tribalAnimTick[],
	int cell_size, int hud_height)
{
	const int frames[NUM_TRIBAL_WARRIORS] = { 0, 1, 2, 3, 4, 5, 6, 7 };
	for (int i = 0; i < NUM_TRIBAL_WARRIORS; i++)
	{
		tribalSpawnFrame[i] = frames[i];
		tribalSpawnX[i] = static_cast<float>(frames[i] * 1136 + 760);
		tribalSpawned[i] = false;
		tribalActive[i] = false;
		tribalHealth[i] = 15;
		tribalOnGround[i] = false;
		tribalX[i] = tribalSpawnX[i];
		tribalY[i] = static_cast<float>(9 * cell_size + hud_height - 84);
		tribalVY[i] = 0;
		tribalDir[i] = -1;
		tribalAnimFrame[i] = 0;
		tribalAnimTick[i] = 0;
	}
}

void update_tribal_warriors(char** lvl, int tribalSpawnFrame[], float tribalSpawnX[],
	bool tribalSpawned[], bool tribalActive[], int tribalHealth[], bool tribalOnGround[],
	float tribalX[], float tribalY[], float tribalVY[], int tribalDir[],
	int tribalAnimFrame[], int tribalAnimTick[],
	int& damage_cooldown, int& health, int& damage_quarters, int shield_timer,
	float player_x, float player_y, int player_width, int player_height,
	int current_frame, int cell_size, int hud_height, int height, int width)
{
	for (int i = 0; i < NUM_TRIBAL_WARRIORS; i++)
	{
		if (!tribalSpawned[i] && tribalSpawnFrame[i] == current_frame)
		{
			tribalSpawned[i] = true;
			tribalActive[i] = true;
			tribalHealth[i] = 15;
			tribalOnGround[i] = false;
			tribalX[i] = tribalSpawnX[i];
			tribalY[i] = static_cast<float>(9 * cell_size + hud_height - 84);
			tribalVY[i] = 0;
			tribalAnimFrame[i] = 0;
			tribalAnimTick[i] = 0;
		}

		if (!tribalActive[i]) continue;

		tribalDir[i] = (player_x < tribalX[i]) ? -1 : 1;
		float next_x = tribalX[i] + tribalDir[i] * 1.8f;
		float front_x = (tribalDir[i] == 1) ? next_x + 56.0f : next_x;
		if (!is_block(front_x, tribalY[i] + 42.0f - hud_height, cell_size, height, width, lvl))
		{
			tribalX[i] = next_x;
		}

		tribalY[i] += tribalVY[i];
		tribalOnGround[i] = false;
		bool hit_floor = false;
		if (tribalVY[i] >= 0)
		{
			float foot_y = tribalY[i] + 84.0f + 1.0f - hud_height;
			hit_floor =
				is_block(tribalX[i] + 6, foot_y, cell_size, height, width, lvl) ||
				is_block(tribalX[i] + 28, foot_y, cell_size, height, width, lvl) ||
				is_block(tribalX[i] + 50, foot_y, cell_size, height, width, lvl);
			if (hit_floor)
			{
				int row = static_cast<int>(foot_y) / cell_size;
				if (row >= 0 && row < height)
				{
					tribalY[i] = static_cast<float>(row * cell_size + hud_height - 84);
					tribalVY[i] = 0;
					tribalOnGround[i] = true;
				}
			}
		}
		if (!hit_floor)
		{
			tribalVY[i] += 1.0f;
			if (tribalVY[i] > 18.0f) tribalVY[i] = 18.0f;
		}

		tribalAnimTick[i]++;
		if (tribalAnimTick[i] >= 10)
		{
			tribalAnimTick[i] = 0;
			tribalAnimFrame[i] = 1 - tribalAnimFrame[i];
		}

		if (tribalY[i] + 84 >= screen_y)
		{
			tribalActive[i] = false;
			continue;
		}

		if (rectangles_overlap(player_x, player_y, static_cast<float>(player_width), static_cast<float>(player_height),
			tribalX[i], tribalY[i], 56.0f, 84.0f) && damage_cooldown == 0)
		{
			hurt_player(health, damage_quarters, shield_timer, 1);
			damage_cooldown = 60;
		}
	}
}

void draw_tribal_warriors(RenderWindow& window, Sprite& spriteA, Sprite& spriteB,
	bool tribalActive[], float tribalX[], float tribalY[], int tribalDir[], int tribalAnimFrame[], float camera_x)
{
	for (int i = 0; i < NUM_TRIBAL_WARRIORS; i++)
	{
		if (!tribalActive[i]) continue;
		Sprite& spr = (tribalAnimFrame[i] == 0) ? spriteA : spriteB;
		spr.setScale(tribalDir[i] * 1.3f, 1.3f);
		spr.setPosition(
			tribalX[i] + 28.0f - camera_x - 32.0f * 1.3f * tribalDir[i],
			tribalY[i]);
		window.draw(spr);
	}
}

void reset_crawlers(bool crawlerSpawned[], bool crawlerActive[], int crawlerHealth[], bool crawlerOnGround[],
	float crawlerX[], float crawlerY[], float crawlerVelocityY[], int crawlerDir[],
	int crawlerAnimFrame[], int crawlerAnimTick[], bool crawlerDropChecked[])
{
	for (int i = 0; i < 4; i++)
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

void reset_flies(bool flySpawned[], bool flyActive[], int flyHealth[], float flyX[], float flyY[],
	float flyBaseY[], float flyMinX[], float flyMaxX[], int flyDir[], int flyTimer[],
	int flyAnimFrame[], int flyAnimTick[], bool flyDropChecked[])
{
	for (int i = 0; i < 6; i++)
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
		flyDropChecked[i] = false;
	}
}

void reset_bullets(float bulletX[], float bulletY[], float bulletStartX[], int bulletDir[], bool bulletActive[])
{
	for (int i = 0; i < 10; i++)
	{
		bulletX[i] = 0;
		bulletY[i] = 0;
		bulletStartX[i] = 0;
		bulletDir[i] = 1;
		bulletActive[i] = false;
	}
}

void reset_grenades(float grenadeX[], float grenadeY[], float grenadeVX[], float grenadeVY[],
	int grenadeState[], int grenadeTimer[])
{
	for (int i = 0; i < 3; i++)
	{
		grenadeX[i] = 0;
		grenadeY[i] = 0;
		grenadeVX[i] = 0;
		grenadeVY[i] = 0;
		grenadeState[i] = 0;
		grenadeTimer[i] = 0;
	}
}

void reset_warriors(bool warriorSpawned[], bool warriorActive[], int warriorHealth[], bool warriorOnGround[],
	float warriorX[], float warriorY[], float warriorVelocityY[], int warriorJumpTimer[],
	int warriorFacing[], int warriorAnimFrame[], float warriorSpawnX[], bool warriorDropChecked[], int cell_size, int hud_height)
{
	for (int i = 0; i < 5; i++)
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
		warriorDropChecked[i] = false;
	}
}

int main()
{
	RenderWindow window(VideoMode(screen_x, screen_y), "VICE: Project Doom", Style::Resize);
	window.setVerticalSyncEnabled(true);
	window.setFramerateLimit(60);

	const int cell_size = 64;
	const int hud_height = 64;
	const int height = 13;
	const int max_frame_count = 8;
	const int frame_width = screen_x;
	const int width = (max_frame_count * frame_width + cell_size - 1) / cell_size;

	int current_level = 1;
	int frame_count = 6;
	float level_pixel_width = static_cast<float>(frame_count * frame_width);
	int level2_attempts_left = 3;

	char** lvl;
	int* crumbling_block_timers = new int[height * width]();

	Font hudFont;
	const char* fontPaths[] = {
		"/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
		"/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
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

	Text hudLabels[4];
	const char* hudLabelText[4] = { "SCORE:", "HP:", "COINS:", "TIME:" };
	for (int i = 0; i < 4; i++)
	{
		hudLabels[i].setFont(hudFont);
		hudLabels[i].setString(hudLabelText[i]);
		hudLabels[i].setCharacterSize(18);
		hudLabels[i].setFillColor(Color(180, 205, 225));
	}

	RectangleShape hudBackground;
	hudBackground.setFillColor(Color(12, 18, 30, 230));

	Text scoreText;
	scoreText.setFont(hudFont);
	scoreText.setCharacterSize(18);
	scoreText.setFillColor(Color::White);

	Text healthText;
	healthText.setFont(hudFont);
	healthText.setCharacterSize(18);
	healthText.setFillColor(Color::White);

	Text coinsText;
	coinsText.setFont(hudFont);
	coinsText.setCharacterSize(18);
	coinsText.setFillColor(Color::White);

	Text timeText;
	timeText.setFont(hudFont);
	timeText.setCharacterSize(18);
	timeText.setFillColor(Color::White);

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
		float icon_width = static_cast<float>(iconTex[i].getSize().x);
		float icon_height = static_cast<float>(iconTex[i].getSize().y);
		float icon_scale = 27.0f / (icon_width > icon_height ? icon_width : icon_height);
		iconSprite[i].setScale(icon_scale, icon_scale);
	}

	Text weaponText[3];
	for (int i = 0; i < 3; i++)
	{
		weaponText[i].setFont(hudFont);
		weaponText[i].setCharacterSize(16);
		weaponText[i].setFillColor(Color::White);
	}

	Texture bulletTex;
	Sprite bulletSprite;
	if (!bulletTex.loadFromFile("Data/bullet_magnum.png"))
	{
		cerr << "Failed to load Data/bullet_magnum.png." << endl;
		return 1;
	}
	bulletSprite.setTexture(bulletTex);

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

	Texture bgTex1;
	Sprite bgSprite1;
	if (!bgTex1.loadFromFile("Data/bg.jpeg"))
	{
		cerr << "Failed to load Data/bg.jpeg." << endl;
		return 1;
	}
	bgSprite1.setTexture(bgTex1);
	bgSprite1.setPosition(0, 0);
	const int bg1_w = static_cast<int>(bgTex1.getSize().x);
	const int bg1_h = static_cast<int>(bgTex1.getSize().y);
	int bg1_view_w = static_cast<int>(bg1_h * (static_cast<float>(screen_x) / screen_y));
	if (bg1_view_w > bg1_w) bg1_view_w = bg1_w;
	bgSprite1.setScale(
		static_cast<float>(screen_x) / bg1_view_w,
		static_cast<float>(screen_y) / bg1_h);
	bgSprite1.setTextureRect(IntRect(0, 0, bg1_view_w, bg1_h));

	Texture bgTex2;
	Sprite bgSprite2;
	if (!bgTex2.loadFromFile("Data/level2_bg.jpg"))
	{
		cerr << "Failed to load Data/level2_bg.jpg." << endl;
		return 1;
	}
	bgSprite2.setTexture(bgTex2);
	bgSprite2.setPosition(0, 0);
	const int bg2_w = static_cast<int>(bgTex2.getSize().x);
	const int bg2_h = static_cast<int>(bgTex2.getSize().y);
	int bg2_view_w = static_cast<int>(bg2_h * (static_cast<float>(screen_x) / screen_y));
	if (bg2_view_w > bg2_w) bg2_view_w = bg2_w;
	bgSprite2.setScale(
		static_cast<float>(screen_x) / bg2_view_w,
		static_cast<float>(screen_y) / bg2_h);
	bgSprite2.setTextureRect(IntRect(0, 0, bg2_view_w, bg2_h));

	Texture ricardoBannerTex;
	Sprite ricardoBannerSprite;
	if (!ricardoBannerTex.loadFromFile("Data/level2_ricardo_port.png"))
	{
		cerr << "Failed to load Data/level2_ricardo_port.png." << endl;
		return 1;
	}
	ricardoBannerSprite.setTexture(ricardoBannerTex);
	ricardoBannerSprite.setPosition(
		(screen_x - static_cast<float>(ricardoBannerTex.getSize().x)) * 0.5f,
		(screen_y - static_cast<float>(ricardoBannerTex.getSize().y)) * 0.5f);

	bool show_ricardo_banner = false;
	Clock ricardo_banner_clock;

	Texture containerTex;
	Sprite containerSprite;
	if (!containerTex.loadFromFile("Data/container_block.png"))
	{
		cerr << "Failed to load Data/container_block.png." << endl;
		return 1;
	}
	containerSprite.setTexture(containerTex);
	containerSprite.setScale(
		static_cast<float>(cell_size) / containerTex.getSize().x,
		static_cast<float>(cell_size) / containerTex.getSize().y);

	Texture steelTexture;
	Sprite steelSprite;
	if (!steelTexture.loadFromFile("Data/steel_block.png"))
	{
		cerr << "Failed to load Data/steel_block.png." << endl;
		return 1;
	}
	steelSprite.setTexture(steelTexture);

	Texture crumblingTexture;
	Sprite crumblingSprite;
	if (!crumblingTexture.loadFromFile("Data/cracked_steel_block.png"))
	{
		cerr << "Failed to load Data/cracked_steel_block.png." << endl;
		return 1;
	}
	crumblingSprite.setTexture(crumblingTexture);

	Texture ladderTex;
	Sprite ladderSprite;
	if (!ladderTex.loadFromFile("Data/ladder.png"))
	{
		cerr << "Failed to load Data/ladder.png." << endl;
		return 1;
	}
	ladderSprite.setTexture(ladderTex);
	ladderSprite.setScale(
		static_cast<float>(cell_size) / ladderTex.getSize().x,
		static_cast<float>(cell_size) / ladderTex.getSize().y);

	Music lvlMusic;
	if (!lvlMusic.openFromFile("Data/mus.mp3"))
	{
		cerr << "Failed to load Data/mus.mp3." << endl;
		return 1;
	}
	lvlMusic.setVolume(20);
	lvlMusic.setLoop(true);
	lvlMusic.play();

	const float level_one_spawn_x = 0;
	const float level_one_spawn_y = 60;
	float player_x = level_one_spawn_x;
	float player_y = level_one_spawn_y;
	int current_frame = 0;
	float speed = 4.0f;
	float crouch_speed = 2.0f;
	float jump_power = -16.0f;
	const float gravity = 1;
	int health = 10;
	int score = 0;
	bool course_clear_awarded = false;
	int game_time_seconds = 250;
	Clock game_time_clock;

	int damage_cooldown = 0;
	bool bottom_edge_damage_latched = false;
	bool onLadder = false;

	unsigned int random_state = 2463534242u;
	int game_frame = 0;
	int damage_quarters = 0;
	int shield_timer = 0;
	int time_dilation_timer = 0;
	int damage_boost_timer = 0;
	bool has_double_jump = false;
	bool double_jump_used = false;
	bool w_was_down = false;
	const float double_jump_power = -14.0f;
	Clock health_drop_clock;
	int coins = 0;
	int powerupType[24];
	float powerupX[24];
	float powerupY[24];
	float powerupVY[24];
	int powerupLife[24];
	bool powerupActive[24];
	clear_powerups(powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
	place_level_powerups(cell_size, hud_height, powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive, 1);

	int current_weapon = 0;
	int magnum_ammo = 15;
	int grenades_left = 3;
	const int magnum_damage = 10;
	const int whip_damage = 10;
	const int grenade_damage = 40;
	float bullet_speed = 14;
	int shoot_cooldown = 0;
	int whip_timer = 0;
	int gun_timer = 0;
	int gun_dir = 1;
	int gun_crouching = 0;
	int gun_aerial = 0;
	int throw_timer = 0;
	int throw_dir = 1;
	int throw_crouching = 0;
	int throw_aerial = 0;

	const int whip_picture_count = 5;
	const int whip_picture_delay = 4;
	const int whip_total_frames = 20;
	int whip_dir = 1;
	int whip_crouching = 0;
	bool whip_hit_this_swing = false;
	bool q_was_down = false;

	float bulletX[10];
	float bulletY[10];
	float bulletStartX[10];
	int bulletDir[10];
	bool bulletActive[10];
	reset_bullets(bulletX, bulletY, bulletStartX, bulletDir, bulletActive);

	float grenadeX[3];
	float grenadeY[3];
	float grenadeVX[3];
	float grenadeVY[3];
	int grenadeState[3];
	int grenadeTimer[3];
	reset_grenades(grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer);

	int warriorSpawnFrame[5] = { 1, 2, 3, 4, 5 };
	float warriorSpawnX[5] = { 1344, 2500, 3584, 4672, 5760 };
	bool warriorSpawned[5];
	bool warriorActive[5];
	int warriorHealth[5];
	bool warriorOnGround[5];
	float warriorX[5];
	float warriorY[5];
	float warriorVelocityY[5];
	int warriorJumpTimer[5];
	int warriorFacing[5];
	int warriorAnimFrame[5];
	bool warriorDropChecked[5];
	reset_warriors(warriorSpawned, warriorActive, warriorHealth, warriorOnGround,
		warriorX, warriorY, warriorVelocityY, warriorJumpTimer,
		warriorFacing, warriorAnimFrame, warriorSpawnX, warriorDropChecked, cell_size, hud_height);

	int crawlerSpawnFrame[4] = { 1, 2, 4, 5 };
	bool crawlerSpawned[4];
	bool crawlerActive[4];
	int crawlerHealth[4];
	bool crawlerOnGround[4];
	float crawlerX[4];
	float crawlerY[4];
	float crawlerVelocityY[4];
	int crawlerDir[4];
	int crawlerAnimFrame[4];
	int crawlerAnimTick[4];
	bool crawlerDropChecked[4];
	reset_crawlers(crawlerSpawned, crawlerActive, crawlerHealth, crawlerOnGround, crawlerX, crawlerY,
		crawlerVelocityY, crawlerDir, crawlerAnimFrame, crawlerAnimTick, crawlerDropChecked);

	int flySpawnFrame[6] = { 1, 2, 2, 3, 4, 5 };
	bool flySpawned[6];
	bool flyActive[6];
	int flyHealth[6];
	float flyX[6];
	float flyY[6];
	float flyBaseY[6];
	float flyMinX[6];
	float flyMaxX[6];
	int flyDir[6];
	int flyTimer[6];
	int flyAnimFrame[6];
	int flyAnimTick[6];
	bool flyDropChecked[6];
	reset_flies(flySpawned, flyActive, flyHealth, flyX, flyY, flyBaseY, flyMinX, flyMaxX,
		flyDir, flyTimer, flyAnimFrame, flyAnimTick, flyDropChecked);

	// Level 2 enemies: 4 Green Shooters, 10 Leopards, 8 Tribal Warriors[cite: 8]
	int shooterSpawnFrame[NUM_GREEN_SHOOTERS];
	float shooterSpawnX[NUM_GREEN_SHOOTERS];
	bool shooterSpawned[NUM_GREEN_SHOOTERS];
	bool shooterActive[NUM_GREEN_SHOOTERS];
	int shooterHealth[NUM_GREEN_SHOOTERS];
	float shooterX[NUM_GREEN_SHOOTERS];
	float shooterY[NUM_GREEN_SHOOTERS];
	int shooterDir[NUM_GREEN_SHOOTERS];
	int shooterCooldown[NUM_GREEN_SHOOTERS];
	int shooterAnimFrame[NUM_GREEN_SHOOTERS];
	int shooterAnimTick[NUM_GREEN_SHOOTERS];
	float eBulletX[24];
	float eBulletY[24];
	float eBulletVX[24];
	bool eBulletActive[24];
	reset_shooters(shooterSpawnFrame, shooterSpawnX, shooterSpawned, shooterActive, shooterHealth,
		shooterX, shooterY, shooterDir, shooterCooldown, shooterAnimFrame, shooterAnimTick,
		eBulletX, eBulletY, eBulletVX, eBulletActive, cell_size, hud_height);

	int leopardSpawnFrame[NUM_LEOPARDS];
	float leopardSpawnX[NUM_LEOPARDS];
	bool leopardSpawned[NUM_LEOPARDS];
	bool leopardActive[NUM_LEOPARDS];
	int leopardHealth[NUM_LEOPARDS];
	bool leopardOnGround[NUM_LEOPARDS];
	float leopardX[NUM_LEOPARDS];
	float leopardY[NUM_LEOPARDS];
	float leopardVY[NUM_LEOPARDS];
	int leopardDir[NUM_LEOPARDS];
	int leopardAnimFrame[NUM_LEOPARDS];
	int leopardAnimTick[NUM_LEOPARDS];
	reset_leopards(leopardSpawnFrame, leopardSpawnX, leopardSpawned, leopardActive, leopardHealth,
		leopardOnGround, leopardX, leopardY, leopardVY, leopardDir, leopardAnimFrame, leopardAnimTick,
		cell_size, hud_height);

	int tribalSpawnFrame[NUM_TRIBAL_WARRIORS];
	float tribalSpawnX[NUM_TRIBAL_WARRIORS];
	bool tribalSpawned[NUM_TRIBAL_WARRIORS];
	bool tribalActive[NUM_TRIBAL_WARRIORS];
	int tribalHealth[NUM_TRIBAL_WARRIORS];
	bool tribalOnGround[NUM_TRIBAL_WARRIORS];
	float tribalX[NUM_TRIBAL_WARRIORS];
	float tribalY[NUM_TRIBAL_WARRIORS];
	float tribalVY[NUM_TRIBAL_WARRIORS];
	int tribalDir[NUM_TRIBAL_WARRIORS];
	int tribalAnimFrame[NUM_TRIBAL_WARRIORS];
	int tribalAnimTick[NUM_TRIBAL_WARRIORS];
	reset_tribal_warriors(tribalSpawnFrame, tribalSpawnX, tribalSpawned, tribalActive, tribalHealth,
		tribalOnGround, tribalX, tribalY, tribalVY, tribalDir, tribalAnimFrame, tribalAnimTick,
		cell_size, hud_height);

	Texture eBulletTex;
	Sprite eBulletSprite;
	if (!eBulletTex.loadFromFile("Data/enemy_bullet.png"))
	{
		cerr << "Failed to load Data/enemy_bullet.png." << endl;
		return 1;
	}
	eBulletSprite.setTexture(eBulletTex);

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

	Texture enemyPackTex[14];
	load_enemy_sprite_pack(enemyPackTex, PlayerTexture);

	Sprite shooterSpriteA;
	Sprite shooterSpriteB;
	shooterSpriteA.setTexture(enemyPackTex[SHOOTER_SPRITE_A]);
	shooterSpriteB.setTexture(enemyPackTex[SHOOTER_SPRITE_B]);

	Sprite leopardSpriteA;
	Sprite leopardSpriteB;
	leopardSpriteA.setTexture(enemyPackTex[LEOPARD_SPRITE_A]);
	leopardSpriteB.setTexture(enemyPackTex[LEOPARD_SPRITE_B]);

	Sprite tribalSpriteA;
	Sprite tribalSpriteB;
	tribalSpriteA.setTexture(enemyPackTex[TRIBAL_SPRITE_A]);
	tribalSpriteB.setTexture(enemyPackTex[TRIBAL_SPRITE_B]);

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

	Texture powerupTex[5];
	Sprite powerupSprite[5];
	const char* powerupFiles[5] = { "Data/powerup_ammo_drop.png", "Data/powerup_health_regen.png",
		"Data/powerup_time_dilation.png", "Data/powerup_double_jump.png", "Data/coin.png" };
	for (int i = 0; i < 5; i++)
	{
		if (!powerupTex[i].loadFromFile(powerupFiles[i]))
		{
			cerr << "Failed to load " << powerupFiles[i] << "." << endl;
			return 1;
		}
		powerupSprite[i].setTexture(powerupTex[i]);
	}

	Text effectText[4];
	for (int i = 0; i < 4; i++)
	{
		effectText[i].setFont(hudFont);
		effectText[i].setCharacterSize(22);
		effectText[i].setFillColor(Color::White);
	}

	lvl = new char* [height];
	for (int i = 0; i < height; i += 1)
	{
		lvl[i] = new char[width];
		for (int j = 0; j < width; j += 1)
		{
			lvl[i][j] = ' ';
		}
	}

	reset_level_map(lvl, crumbling_block_timers, height, width, current_level);
	float last_safe_x = player_x;
	bool has_last_safe_position = false;

	Event ev;
	while (window.isOpen())
	{
		decrement_game_timer(game_time_seconds, game_time_clock);

		while (window.pollEvent(ev))
		{
			if (ev.type == Event::Closed)
			{
				window.close();
			}
		}

		if (Keyboard::isKeyPressed(Keyboard::Escape))
		{
			window.close();
		}

		if (show_ricardo_banner && ricardo_banner_clock.getElapsedTime().asSeconds() >= 4.0f)
		{
			show_ricardo_banner = false;
		}

		char ladder_tile_type = ' ';
		bool near_ladder = touching_ladder(lvl, player_x, player_y, PlayerWidth, PlayerHeight,
			cell_size, hud_height, height, width, ladder_tile_type);

		bool w_held = Keyboard::isKeyPressed(Keyboard::W);
		bool s_held = Keyboard::isKeyPressed(Keyboard::S);

		if (current_level == 2 && near_ladder && (w_held || s_held))
		{
			onLadder = true;
			crouch_held = 0;
			velocityY = 0;
			if (w_held)
			{
				player_y -= 4.0f;
				if (player_y <= hud_height + cell_size * 7)
				{
					if (current_frame < frame_count - 1)
					{
						current_frame++;
						player_x = static_cast<float>(current_frame * frame_width + cell_size * 2);
						player_y = static_cast<float>(11 * cell_size + hud_height - PlayerHeight);
						onLadder = false;
					}
				}
			}
			else if (s_held)
			{
				player_y += 4.0f;
				if (player_y + PlayerHeight >= 11 * cell_size + hud_height)
				{
					if (current_frame > 0)
					{
						current_frame--;
						player_x = static_cast<float>(current_frame * frame_width + cell_size * 15);
						player_y = static_cast<float>(8 * cell_size + hud_height - PlayerHeight);
						onLadder = false;
					}
				}
			}
		}
		else if (!near_ladder || onGround)
		{
			onLadder = false;
		}

		float old_x = player_x;
		bool left_held = Keyboard::isKeyPressed(Keyboard::A);
		bool right_held = Keyboard::isKeyPressed(Keyboard::D);
		crouch_held = (!onLadder && s_held && onGround) ? 1 : 0;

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

		if (player_x < 0) player_x = 0;
		if (player_x > level_pixel_width - PlayerWidth)
			player_x = level_pixel_width - PlayerWidth;

		if (player_hits_block(lvl, player_x, player_y, cell_size, hud_height,
			PlayerHeight, PlayerWidth, height, width))
		{
			player_x = old_x;
		}

		if (current_level == 1)
		{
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
		}
		else
		{
			float min_fx = static_cast<float>(current_frame * frame_width);
			float max_fx = static_cast<float>((current_frame + 1) * frame_width - PlayerWidth);
			if (player_x < min_fx) player_x = min_fx;
			if (player_x > max_fx) player_x = max_fx;
		}

		if (current_frame == frame_count - 1 &&
			player_x > level_pixel_width - PlayerWidth)
		{
			player_x = level_pixel_width - PlayerWidth;
		}

		if (current_level == 1 && current_frame == frame_count - 1 &&
			(player_x + PlayerWidth >= level_pixel_width - 2.0f || (near_ladder && w_held)))
		{
			if (!course_clear_awarded)
			{
				score += 1000;
				course_clear_awarded = true;
			}
			current_level = 2;
			frame_count = 8;
			level_pixel_width = static_cast<float>(frame_count * frame_width);
			level2_attempts_left = 3;
			current_frame = 0;
			player_x = static_cast<float>(cell_size * 2);
			player_y = static_cast<float>(11 * cell_size + hud_height - PlayerHeight);
			velocityY = 0;
			onGround = false;
			onLadder = false;
			game_time_seconds = 300;
			game_time_clock.restart();
			reset_level_map(lvl, crumbling_block_timers, height, width, 2);
			clear_powerups(powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
			place_level_powerups(cell_size, hud_height, powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive, 2);
			reset_bullets(bulletX, bulletY, bulletStartX, bulletDir, bulletActive);
			reset_grenades(grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer);
			reset_shooters(shooterSpawnFrame, shooterSpawnX, shooterSpawned, shooterActive, shooterHealth,
				shooterX, shooterY, shooterDir, shooterCooldown, shooterAnimFrame, shooterAnimTick,
				eBulletX, eBulletY, eBulletVX, eBulletActive, cell_size, hud_height);
			reset_leopards(leopardSpawnFrame, leopardSpawnX, leopardSpawned, leopardActive, leopardHealth,
				leopardOnGround, leopardX, leopardY, leopardVY, leopardDir, leopardAnimFrame, leopardAnimTick,
				cell_size, hud_height);
			reset_tribal_warriors(tribalSpawnFrame, tribalSpawnX, tribalSpawned, tribalActive, tribalHealth,
				tribalOnGround, tribalX, tribalY, tribalVY, tribalDir, tribalAnimFrame, tribalAnimTick,
				cell_size, hud_height);
			last_safe_x = player_x;
			has_last_safe_position = true;
			show_ricardo_banner = true;
			ricardo_banner_clock.restart();
		}

		float camera_x = static_cast<float>(current_frame * frame_width);
		if (current_level == 1)
		{
			int bg_left = (bg1_w - bg1_view_w) * current_frame / (frame_count - 1);
			bgSprite1.setTextureRect(IntRect(bg_left, 0, bg1_view_w, bg1_h));
		}
		else
		{
			int bg_left = (bg2_w - bg2_view_w) * current_frame / (frame_count - 1);
			bgSprite2.setTextureRect(IntRect(bg_left, 0, bg2_view_w, bg2_h));
		}

		bool want_jump = w_held && !onLadder;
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
			velocityY = double_jump_power;
			double_jump_used = true;
			crouch_held = 0;
			anim_state = 1;
			frame_index = 5;
			frame_tick = 0;
		}
		w_was_down = want_jump;

		window.clear();
		player_gravity(lvl, velocityY, onGround, onLadder, gravity, terminal_Velocity,
			player_x, player_y, cell_size, hud_height, PlayerHeight, PlayerWidth, height, width);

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
			if (current_level == 2)
			{
				level2_attempts_left--;
				if (level2_attempts_left > 0)
				{
					level_restarted = true;
					health = 10;
					damage_quarters = 0;
					game_time_seconds = 300;
					game_time_clock.restart();
					current_frame = 0;
					player_x = static_cast<float>(cell_size * 2);
					player_y = static_cast<float>(11 * cell_size + hud_height - PlayerHeight);
					velocityY = 0;
					onGround = false;
					onLadder = false;
					reset_level_map(lvl, crumbling_block_timers, height, width, 2);
					reset_bullets(bulletX, bulletY, bulletStartX, bulletDir, bulletActive);
					reset_grenades(grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer);
					reset_shooters(shooterSpawnFrame, shooterSpawnX, shooterSpawned, shooterActive, shooterHealth,
						shooterX, shooterY, shooterDir, shooterCooldown, shooterAnimFrame, shooterAnimTick,
						eBulletX, eBulletY, eBulletVX, eBulletActive, cell_size, hud_height);
					reset_leopards(leopardSpawnFrame, leopardSpawnX, leopardSpawned, leopardActive, leopardHealth,
						leopardOnGround, leopardX, leopardY, leopardVY, leopardDir, leopardAnimFrame, leopardAnimTick,
						cell_size, hud_height);
					reset_tribal_warriors(tribalSpawnFrame, tribalSpawnX, tribalSpawned, tribalActive, tribalHealth,
						tribalOnGround, tribalX, tribalY, tribalVY, tribalDir, tribalAnimFrame, tribalAnimTick,
						cell_size, hud_height);
					clear_powerups(powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
					place_level_powerups(cell_size, hud_height, powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive, 2);
					last_safe_x = player_x;
					has_last_safe_position = true;
				}
				else
				{
					level_restarted = true;
					current_level = 1;
					frame_count = 6;
					level_pixel_width = static_cast<float>(frame_count * frame_width);
					level2_attempts_left = 3;
					health = 10;
					damage_quarters = 0;
					shield_timer = 0;
					time_dilation_timer = 0;
					damage_boost_timer = 0;
					has_double_jump = false;
					double_jump_used = false;
					player_x = level_one_spawn_x;
					player_y = level_one_spawn_y;
					current_frame = 0;
					game_time_seconds = 250;
					game_time_clock.restart();
					velocityY = 0;
					onGround = false;
					onLadder = false;
					reset_level_map(lvl, crumbling_block_timers, height, width, 1);
					reset_warriors(warriorSpawned, warriorActive, warriorHealth, warriorOnGround,
						warriorX, warriorY, warriorVelocityY, warriorJumpTimer,
						warriorFacing, warriorAnimFrame, warriorSpawnX, warriorDropChecked, cell_size, hud_height);
					reset_crawlers(crawlerSpawned, crawlerActive, crawlerHealth, crawlerOnGround, crawlerX, crawlerY,
						crawlerVelocityY, crawlerDir, crawlerAnimFrame, crawlerAnimTick, crawlerDropChecked);
					reset_flies(flySpawned, flyActive, flyHealth, flyX, flyY, flyBaseY, flyMinX, flyMaxX,
						flyDir, flyTimer, flyAnimFrame, flyAnimTick, flyDropChecked);
					reset_bullets(bulletX, bulletY, bulletStartX, bulletDir, bulletActive);
					reset_grenades(grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer);
					clear_powerups(powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
					place_level_powerups(cell_size, hud_height, powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive, 1);
					last_safe_x = player_x;
					has_last_safe_position = false;
				}
			}
			else
			{
				level_restarted = true;
				health = 10;
				score = 0;
				coins = 0;
				course_clear_awarded = false;
				damage_quarters = 0;
				shield_timer = 0;
				time_dilation_timer = 0;
				damage_boost_timer = 0;
				has_double_jump = false;
				double_jump_used = false;
				health_drop_clock.restart();
				player_x = level_one_spawn_x;
				player_y = level_one_spawn_y;
				current_frame = 0;
				game_time_seconds = 250;
				game_time_clock.restart();
				current_weapon = 0;
				magnum_ammo = 15;
				grenades_left = 3;
				velocityY = 0;
				onGround = false;
				onLadder = false;
				reset_level_map(lvl, crumbling_block_timers, height, width, 1);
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
					flyDir, flyTimer, flyAnimFrame, flyAnimTick, flyDropChecked);
				q_was_down = Keyboard::isKeyPressed(Keyboard::Q);
				reset_bullets(bulletX, bulletY, bulletStartX, bulletDir, bulletActive);
				reset_grenades(grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer);
				clear_powerups(powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
				place_level_powerups(cell_size, hud_height, powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive, 1);
			}
		}

		camera_x = static_cast<float>(current_frame * frame_width);
		if (current_level == 1)
		{
			int bg_left = (bg1_w - bg1_view_w) * current_frame / (frame_count - 1);
			bgSprite1.setTextureRect(IntRect(bg_left, 0, bg1_view_w, bg1_h));
		}
		else
		{
			int bg_left = (bg2_w - bg2_view_w) * current_frame / (frame_count - 1);
			bgSprite2.setTextureRect(IntRect(bg_left, 0, bg2_view_w, bg2_h));
		}

		if (respawned)
		{
			current_frame = static_cast<int>(player_x / frame_width);
			if (current_frame >= frame_count) current_frame = frame_count - 1;
			camera_x = static_cast<float>(current_frame * frame_width);
		}
		if (onGround)
		{
			last_safe_x = player_x;
			has_last_safe_position = true;
		}

		update_crumbling_blocks(lvl, crumbling_block_timers, onGround, player_x, player_y,
			PlayerWidth, PlayerHeight, cell_size, hud_height, height, width);

		game_frame++;
		random_state++;
		bool world_updates_now = true;
		if (time_dilation_timer > 0 && game_frame % 2 == 1)
		{
			world_updates_now = false;
		}

		if (world_updates_now)
		{
			if (current_level == 1)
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
			else
			{
				update_shooters(lvl, shooterSpawnFrame, shooterSpawnX, shooterSpawned, shooterActive, shooterHealth,
					shooterX, shooterY, shooterDir, shooterCooldown, shooterAnimFrame, shooterAnimTick,
					eBulletX, eBulletY, eBulletVX, eBulletActive,
					damage_cooldown, health, damage_quarters, shield_timer, player_x, player_y,
					PlayerWidth, PlayerHeight, current_frame, cell_size, hud_height, height, width, camera_x);

				update_leopards(lvl, leopardSpawnFrame, leopardSpawnX, leopardSpawned, leopardActive, leopardHealth,
					leopardOnGround, leopardX, leopardY, leopardVY, leopardDir, leopardAnimFrame, leopardAnimTick,
					damage_cooldown, health, damage_quarters, shield_timer, player_x, player_y,
					PlayerWidth, PlayerHeight, current_frame, cell_size, hud_height, height, width);

				update_tribal_warriors(lvl, tribalSpawnFrame, tribalSpawnX, tribalSpawned, tribalActive, tribalHealth,
					tribalOnGround, tribalX, tribalY, tribalVY, tribalDir, tribalAnimFrame, tribalAnimTick,
					damage_cooldown, health, damage_quarters, shield_timer, player_x, player_y,
					PlayerWidth, PlayerHeight, current_frame, cell_size, hud_height, height, width);
			}
		}

		update_powerups(lvl, powerupX, powerupY, powerupVY, powerupLife, powerupActive,
			cell_size, hud_height, height, width);

		int picked = collect_powerup(player_x, player_y, PlayerWidth, PlayerHeight,
			powerupType, powerupX, powerupY, powerupActive);
		while (picked != -1)
		{
			switch (picked)
			{
			case 0:
				if (random_number(random_state, 2) == 0)
				{
					magnum_ammo = magnum_ammo + 5;
				}
				else
				{
					damage_boost_timer = 600;
				}
				break;

			case 1:
				give_health(health, 10);
				shield_timer = 240;
				break;

			case 2:
				time_dilation_timer = 420;
				break;

			case 3:
				has_double_jump = true;
				break;

			case 4:
				coins++;
				break;
			}

			picked = collect_powerup(player_x, player_y, PlayerWidth, PlayerHeight,
				powerupType, powerupX, powerupY, powerupActive);
		}

		show_jump(onGround, onLadder, frame_index);

		if (current_level == 1)
		{
			display_level(window, lvl, bgSprite1, containerSprite, steelSprite, crumblingSprite, ladderSprite,
				height, width, cell_size, hud_height, camera_x);
		}
		else
		{
			display_level(window, lvl, bgSprite2, containerSprite, steelSprite, crumblingSprite, ladderSprite,
				height, width, cell_size, hud_height, camera_x);
		}

		if (damage_cooldown > 0) damage_cooldown--;
		if (shield_timer > 0) shield_timer--;
		if (time_dilation_timer > 0) time_dilation_timer--;
		if (damage_boost_timer > 0) damage_boost_timer--;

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

		if (shoot_cooldown > 0) shoot_cooldown--;
		if (whip_timer > 0) whip_timer--;
		if (gun_timer > 0) gun_timer--;
		if (throw_timer > 0) throw_timer--;

		if (Keyboard::isKeyPressed(Keyboard::Space) && shoot_cooldown == 0 &&
			health > 0 && !level_restarted)
		{
			if (current_weapon == 0 && whip_timer == 0)
			{
				whip_timer = whip_total_frames;
				whip_dir = facing;
				whip_crouching = crouch_held;
				whip_hit_this_swing = false;
				shoot_cooldown = 25;
			}
			else if (current_weapon == 1 && magnum_ammo > 0)
			{
				float bullet_h = (float)bulletTex.getSize().y;
				float gun_y = player_y + 34;
				if (crouch_held == 1)
				{
					gun_y = player_y + 60;
				}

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
				gun_crouching = (crouch_held == 1 && onGround) ? 1 : 0;
				gun_aerial = onGround ? 0 : 1;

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
					throw_crouching = (crouch_held == 1 && onGround) ? 1 : 0;
					throw_aerial = onGround ? 0 : 1;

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
			float whip_left = player_x;
			if (whip_dir == -1)
			{
				whip_left = player_x - whip_range;
			}
			float whip_width = PlayerWidth + whip_range;
			for (int enemy = 0; enemy < 5; enemy++)
			{
				float warrior_left = warriorX[enemy];
				if (warriorActive[enemy] &&
					rectangles_overlap(whip_left, player_y, whip_width, PlayerHeight,
						warrior_left, warriorY[enemy], 54, 96))
				{
					warriorHealth[enemy] -= whip_damage;
					if (warriorHealth[enemy] <= 0)
					{
						warriorHealth[enemy] = 0;
						warriorActive[enemy] = false;
						score += 75;
					}
					whip_hit_this_swing = true;
					break;
				}
			}

			if (!whip_hit_this_swing &&
				damage_first_enemy_in_group(4, crawlerActive, crawlerHealth, crawlerX, crawlerY,
					60, 64, whip_left, player_y, whip_width, PlayerHeight, whip_damage, 50, score))
			{
				whip_hit_this_swing = true;
			}
			if (!whip_hit_this_swing &&
				damage_first_enemy_in_group(6, flyActive, flyHealth, flyX, flyY,
					66, 44, whip_left, player_y, whip_width, PlayerHeight, whip_damage, 75, score))
			{
				whip_hit_this_swing = true;
			}
			if (!whip_hit_this_swing &&
				damage_first_enemy_in_group(NUM_GREEN_SHOOTERS, shooterActive, shooterHealth, shooterX, shooterY,
					60, 84, whip_left, player_y, whip_width, PlayerHeight, whip_damage, 100, score))
			{
				whip_hit_this_swing = true;
			}
			if (!whip_hit_this_swing &&
				damage_first_enemy_in_group(NUM_LEOPARDS, leopardActive, leopardHealth, leopardX, leopardY,
					64, 48, whip_left, player_y, whip_width, PlayerHeight, whip_damage, 90, score))
			{
				whip_hit_this_swing = true;
			}
			if (!whip_hit_this_swing &&
				damage_first_enemy_in_group(NUM_TRIBAL_WARRIORS, tribalActive, tribalHealth, tribalX, tribalY,
					56, 84, whip_left, player_y, whip_width, PlayerHeight, whip_damage, 95, score))
			{
				whip_hit_this_swing = true;
			}
		}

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
				shooterActive, shooterHealth, shooterX, shooterY,
				leopardActive, leopardHealth, leopardX, leopardY,
				tribalActive, tribalHealth, tribalX, tribalY,
				current_magnum_damage, cell_size, hud_height, height, width, camera_x, score);
			update_grenades(lvl, grenadeX, grenadeY, grenadeVX, grenadeVY, grenadeState, grenadeTimer,
				warriorActive, warriorHealth, warriorX, warriorY,
				crawlerActive, crawlerHealth, crawlerX, crawlerY, flyActive, flyHealth, flyX, flyY,
				shooterActive, shooterHealth, shooterX, shooterY,
				leopardActive, leopardHealth, leopardX, leopardY,
				tribalActive, tribalHealth, tribalX, tribalY,
				explosionTex, grenade_damage, cell_size, hud_height, height, width, score);
		}

		check_enemy_drops(5, warriorSpawned, warriorActive, warriorHealth, warriorDropChecked,
			warriorX, warriorY, 54, 96, random_state, health_drop_clock,
			powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
		check_enemy_drops(4, crawlerSpawned, crawlerActive, crawlerHealth, crawlerDropChecked,
			crawlerX, crawlerY, 60, 64, random_state, health_drop_clock,
			powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);
		check_enemy_drops(6, flySpawned, flyActive, flyHealth, flyDropChecked,
			flyX, flyY, 66, 44, random_state, health_drop_clock,
			powerupType, powerupX, powerupY, powerupVY, powerupLife, powerupActive);

		int draw_index = frame_index;
		int draw_dir = facing;

		if (whip_timer > 0)
		{
			int whip_step = (whip_total_frames - whip_timer) / whip_picture_delay;
			if (whip_step > whip_picture_count - 1)
			{
				whip_step = whip_picture_count - 1;
			}
			draw_dir = whip_dir;
			draw_index = (whip_crouching == 1) ? (35 + whip_step) : (13 + whip_step);
		}
		else if (gun_timer > 0)
		{
			int gun_step = gun_timer > 5 ? 0 : 1;
			draw_dir = gun_dir;
			if (gun_aerial == 1) draw_index = 42 + gun_step;
			else if (gun_crouching == 1) draw_index = 44 + gun_step;
			else draw_index = 40 + gun_step;
		}
		else if (throw_timer > 0)
		{
			int throw_step = (20 - throw_timer) / 5;
			if (throw_step > 3) throw_step = 3;
			draw_dir = throw_dir;
			if (throw_aerial == 1) draw_index = 51 + throw_step;
			else if (throw_crouching == 1) draw_index = 55 + throw_step;
			else draw_index = 46 + throw_step;
		}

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

		if (current_level == 1)
		{
			draw_jump_warriors(window, warriorSprite1, warriorSprite2,
				warriorActive, warriorX, warriorY, warriorAnimFrame,
				warriorFacing, camera_x);
			draw_crawlers(window, crawlerSprite1, crawlerSprite2,
				crawlerActive, crawlerX, crawlerY, crawlerAnimFrame, crawlerDir, camera_x);
			draw_flies(window, flySprite1, flySprite2,
				flyActive, flyX, flyY, flyAnimFrame, flyDir, camera_x);
		}
		else
		{
			draw_shooters(window, shooterSpriteA, shooterSpriteB, eBulletSprite,
				shooterActive, shooterX, shooterY, shooterDir, shooterAnimFrame,
				eBulletX, eBulletY, eBulletVX, eBulletActive, camera_x);
			draw_leopards(window, leopardSpriteA, leopardSpriteB,
				leopardActive, leopardX, leopardY, leopardDir, leopardAnimFrame, camera_x);
			draw_tribal_warriors(window, tribalSpriteA, tribalSpriteB,
				tribalActive, tribalX, tribalY, tribalDir, tribalAnimFrame, camera_x);
		}

		draw_bullets(window, bulletSprite, bulletTex, bulletX, bulletY, bulletDir, bulletActive, camera_x);
		draw_grenades(window, grenadeSprite, explosionSprite, explosionTex, grenadeX, grenadeY, grenadeState, camera_x);

		if (show_ricardo_banner)
		{
			window.draw(ricardoBannerSprite);
		}

		hudBackground.setSize(Vector2f(static_cast<float>(window.getSize().x),
			static_cast<float>(hud_height)));
		window.draw(hudBackground);

		char numeric_text[sizeof(int) * 3 + 2];
		int_to_chars(score, numeric_text);
		scoreText.setString(numeric_text);
		int_to_chars(health, numeric_text);
		healthText.setString(numeric_text);
		int_to_chars(coins, numeric_text);
		coinsText.setString(numeric_text);
		int_to_chars(game_time_seconds, numeric_text);
		timeText.setString(numeric_text);

		Text* hudValues[4] = { &scoreText, &healthText, &coinsText, &timeText };
		float stat_column_width = static_cast<float>(window.getSize().x) / 4.0f;
		for (int i = 0; i < 4; i++)
		{
			float group_x = i * stat_column_width + (stat_column_width - 184.0f) / 2.0f;
			hudLabels[i].setPosition(group_x, 4.0f);
			hudValues[i]->setPosition(group_x + 80.0f, 4.0f);
			window.draw(hudLabels[i]);
			window.draw(*hudValues[i]);
		}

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
			float weapon_column_width = static_cast<float>(window.getSize().x) / 3.0f;
			float group_x = i * weapon_column_width + (weapon_column_width - 120.0f) / 2.0f;
			iconSprite[i].setPosition(group_x, 32.0f);
			weaponText[i].setPosition(group_x + 36.0f, 36.0f);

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

	lvlMusic.stop();
	delete[] crumbling_block_timers;
	for (int i = 0; i < height; i++)
	{
		delete[] lvl[i];
	}
	delete[] lvl;

	return 0;
}
