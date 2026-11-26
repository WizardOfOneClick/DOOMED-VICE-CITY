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

// Checks for tile #.
bool is_block(float x, float y, int cell_size, int height, int width, char** lvl)
{
// so that player doesn't go outside the screen.
if (x < 0 || y < 0) return true; 

//converting x and y to row and column 
int col = (int)x / cell_size; 
int row = (int)y / cell_size; 
// Validation for row and column to be within the level bounds
if (row < 0 || row >= height || col < 0 || col >= width) return false; 
// if true, then the player is on a block, otherwise not.
return lvl[row][col] == '#'; 
}

void display_level(RenderWindow& window, char** lvl, Texture& bgTex, Sprite& bgSprite, Texture& blockTexture, Sprite& blockSprite, const int height, const int width, const int cell_size)
{
	window.draw(bgSprite);

	for (int i = 0; i < height; i += 1)
	{
		for (int j = 0; j < width; j += 1)
		{
			if (lvl[i][j] == '#')
			{
				blockSprite.setPosition(j * cell_size, i * cell_size);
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

float foot_y = player_y + Pheight + 1; // Paon ke bilkul neeche ka y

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

//level specifics
const int cell_size = 64;
const int height = 14;
const int width = 18;
char** lvl;

//level and background textures and sprites
 Texture bgTex;
Sprite bgSprite;
Texture blockTexture;
Sprite blockSprite;

bgTex.loadFromFile("Data/bg.png");
bgSprite.setTexture(bgTex);
bgSprite.setPosition(0, 0);

blockTexture.loadFromFile("Data/block1.png");
blockSprite.setTexture(blockTexture);

//Music initialisation
Music lvlMusic;

lvlMusic.openFromFile("Data/mus.ogg");
lvlMusic.setVolume(20);
lvlMusic.play();
lvlMusic.setLoop(true);

//player data
float player_x = 780;
float player_y = 60;
float speed = 4.0f;      // Left/right walk speed
float jump_power = -14.0f; // Upar jump karne ki speed
const float gravity = 1;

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
PlayerSprite.setScale(3, 3);
PlayerSprite.setPosition(player_x, player_y);

//creating level array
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
	lvl[13][j] = '#'; 
	}

	Event ev;
	//main loop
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

		//presing escape to close
		if (Keyboard::isKeyPressed(Keyboard::Escape))
		{
			window.close();
		}

		//Moving left and right
		// Return to x position if there is a block on the side
		float old_x = player_x; 

	if (Keyboard::isKeyPressed(Keyboard::Left) || Keyboard::isKeyPressed(Keyboard::A))
		{
	// Left movement
		player_x -= speed; 
	}
	if (Keyboard::isKeyPressed(Keyboard::Right) || Keyboard::isKeyPressed(Keyboard::D))
	{
	// Right movement
	player_x += speed; 
	}

	// Keepoing the player within the screen boundary edges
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

		display_level(window, lvl, bgTex, bgSprite, blockTexture, blockSprite, height, width, cell_size);
		player_gravity(lvl, offset_y, velocityY, onGround, gravity, terminal_Velocity, player_x, player_y, cell_size, PlayerHeight, PlayerWidth, height, width);
		PlayerSprite.setPosition(player_x, player_y);
		window.draw(PlayerSprite);

		window.display();
	}

	//stopping music and deleting level array
	lvlMusic.stop();
	for (int i = 0; i < height; i++)
	{
		delete[] lvl[i];
	}
	delete[] lvl;

	return 0;
}