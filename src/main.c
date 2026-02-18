
#include "raylib.h"

#include "resource_dir.h"
	// utility header for SearchAndSetResourceDir
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define ENEMY_MNUMBER 3
#define PLAYER_SPEED 700
#define MISSILE_SPEED 800
#define ENEMY_SPEED 200

typedef struct missile{
	Texture texture;
	int speed;
	int posX;
	int posY;
	Color color;
	Rectangle box;
} missile;

typedef struct node {
	missile* projectile;
	struct node* nextNode;
}node;

typedef struct linkedList {
	node* head;
	node* tail;
	int len;
	void (*init) (struct linkedList* self);
	void (*prependNode) (struct linkedList* self, missile* projectile);
	void (*appendNode) (struct linkedList* self, missile* projectile);
	void (*deleteNode) (struct linkedList* self, node* toDelete);
	void (*freeList) (struct linkedList* self);
	int  (*GetLengh) (struct linkedList* self);
} linkedList;

typedef struct character{
	Texture *currentTexture;
	Texture leftTexture;
	Texture rightTexture;
	Texture stillTexture;
	int posX;
	int posY;
	int speed;
	Color color;
	Rectangle box;
	void (*move) (struct character* self);
}character;

typedef struct enemy{
	Texture texture;
	Vector2 position;
	Color color;
	Rectangle box;
	int speed;
	void (*initEnemy)(struct enemy* self, Texture* enemyTexture);
	void (*moveEnemy) (struct enemy* slef);
	void (*reset) (struct enemy* self);
}enemy;

void move(character* self){
	if (IsKeyDown(KEY_A) && self->posX > 0) {
		self->posX -= self->speed * GetFrameTime();
		self->currentTexture = &self->leftTexture;
	}
	else if (IsKeyDown(KEY_D) && self->posX < (GetScreenWidth() - self->currentTexture->width)) {
		self->posX += self->speed * GetFrameTime();
		self->currentTexture = &self->rightTexture;
	}
	else if (IsKeyDown(KEY_W) && self->posY > 0) {
		self->posY -= self->speed * GetFrameTime();
		self->currentTexture = &self->stillTexture;
	}
	else if (IsKeyDown(KEY_S) && self->posY < (GetScreenHeight()-self->currentTexture->height)) {
		self->posY += self->speed * GetFrameTime();
		self->currentTexture = &self->stillTexture;
	}
	else {
		self->currentTexture = &self->stillTexture;
	}
	self->box.x=self->posX;
	self->box.y=self->posY;
	return;
}

void appendNode(struct linkedList* self, missile* projectile) {
	node* next = malloc(sizeof(node));
	next->projectile = projectile;
	next->nextNode = NULL;
	if (self->head == NULL) {
		self->head = next;
		self->tail = next;
	}
	else {
		self->tail->nextNode = next;
		self->tail = next;
	}
	
	self->len++;
}
void prependNode(struct linkedList* self, missile* projectile) {
	node* nextHead = malloc(sizeof(node));
	nextHead->projectile = projectile;
	nextHead->nextNode = self->head;
	self->head = nextHead;
	self->len++;
}
void deleteNode(struct linkedList* self, node* toDelete) {
	
	if (self == NULL || toDelete == NULL || self->head ==  NULL) return;

	if (toDelete == self->head){
		self->head = self->head->nextNode;
		free(toDelete->projectile);
		free(toDelete);
		return;
	}

	node* transv = self->head;
	while(transv != NULL) {
		if (transv->nextNode == toDelete) {
			transv->nextNode = toDelete->nextNode;
			free(toDelete->projectile);
			free(toDelete);
			if (self->tail == toDelete) self->tail = transv;
			return;
		}
		else {
			transv = transv->nextNode;
		}
	}
	
}
void freeList(struct linkedList* self) {
	node* transv = self->head;
	while(transv != NULL) {
		free(transv->projectile);
		transv->projectile = NULL;
		node* nextToFree = transv->nextNode;
		free(transv);
		transv = nextToFree;
	}
	self->len = 0;
	return;
}
int GetLengh(struct linkedList* self){
	return self->len;
}
void init(struct linkedList* self) {
	self->head = NULL;
	self->tail = NULL;
	self->appendNode = appendNode;
	self->deleteNode = deleteNode;
	self->prependNode = prependNode;
	self->freeList = freeList;
	self->GetLengh = GetLengh;
	self->len = 0;
}

void moveEnemy(struct enemy* self){
	self->position = (Vector2){self->position.x,self->position.y+(self->speed*GetFrameTime())};
	self->box.x = self->position.x;
	self->box.y = self->position.y;
}

void reset(struct enemy* self) {
	int newX = rand() % (GetScreenWidth() - 20);
	self->position = (Vector2){newX,-GetScreenHeight() - self->texture.height};
	self->box.x = self->position.x;
	self->box.y = self->position.y;
}

void initEnemy(struct enemy* self, Texture* enemyTexture){
	int x = rand() % (GetScreenWidth() - 20);
	self->texture = *(enemyTexture);
	self->box = (Rectangle){self->position.x,self->position.y,
							self->texture.width,self->texture.height};
	self->position = (Vector2){x,-GetScreenHeight()};
	self->color = WHITE;
	self->moveEnemy = moveEnemy;
	self->reset = reset;
	self->speed = ENEMY_SPEED;
}


int main ()
{
	// Tell the window to use vsync and work on high DPI displays
	SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);

	// Create the window and OpenGL context
	InitWindow(1280, 800, "Hello Raylib");
	srand(time(NULL));
	// Utility function from resource_dir.h to find the resources folder and set it as the current working directory so we can load from it
	SearchAndSetResourceDir("resources");

	SetTargetFPS(60);

	character myMan;
	myMan.stillTexture= LoadTexture("player_r_m.png");
	myMan.leftTexture = LoadTexture("player_r_l1.png");
	myMan.rightTexture = LoadTexture("player_r_r2.png");
	myMan.currentTexture = &myMan.stillTexture;
	myMan.posX = 400;
	myMan.posY = 200;
	myMan.color = WHITE;
	myMan.move = move;
	myMan.box = (Rectangle){myMan.posX,myMan.posY,myMan.currentTexture->width,myMan.currentTexture->height};
	myMan.speed = PLAYER_SPEED;
	
	int score = 0;
	int lives = 5;

	linkedList list;
	list.init = init;
	list.init(&list);

	Texture missileTexture = LoadTexture("vulcan_1.png");
	Texture enemyTexture = LoadTexture("enemy_2_g_l2.png");
	Texture2D backGround = LoadTexture("BG.png");
	float backgroundScroll = 0.0f;

	enemy enemyShip[ENEMY_MNUMBER];
	for (int i = 0; i < ENEMY_MNUMBER; i++){
		enemyShip[i].initEnemy = initEnemy;
		enemyShip[i].initEnemy(&enemyShip[i],&enemyTexture);
	}
	
	// game loop
	while (!WindowShouldClose())		// run the loop until the user presses ESCAPE or presses the Close button on the window
	{
		backgroundScroll -= 0.7f;
		if (backgroundScroll <= -backGround.height*2) backgroundScroll = 0.0f;
		if (lives > 0) {
			myMan.move(&myMan);
			if(IsKeyReleased(KEY_SPACE)){
				missile *projectile = malloc(sizeof(missile));
				projectile->texture = missileTexture;
				projectile->posX = myMan.posX + myMan.currentTexture->width/2;
				projectile->posY = myMan.posY - 5;
				projectile->color = WHITE;
				projectile->speed = MISSILE_SPEED;
				projectile->box = (Rectangle){projectile->posX,projectile->posY,projectile->texture.width,projectile->texture.height};
				list.appendNode(&list,projectile);
			}
		}
		
		if (IsKeyDown(KEY_ESCAPE)) break;
		BeginDrawing();
		
		// Setup the back buffer for drawing (clear color and depth buffers)
		ClearBackground(BLACK);

		//Draws twice the scrolling background
		DrawTextureEx(backGround,(Vector2){0.0f,-backgroundScroll},0.0f,2.0f,WHITE);
		DrawTextureEx(backGround, (Vector2){0.0f,-backGround.height*2-backgroundScroll},0.0f,2.0f,WHITE);		
		// draw some text using the default font
		if (lives <= 0)
		{
			DrawText("Game Over",GetScreenWidth()/2.0f,GetScreenHeight()/2.0f,20,WHITE);
			DrawText("Press Esc to leave",GetScreenWidth()/2.0f,GetScreenHeight()/2.0f + 50,10,WHITE);
		}
		DrawText(TextFormat("Score: %d",score),100,100,20,WHITE);
		DrawText(TextFormat("Lives: %d",lives),100,50,20,WHITE);

		// draw our texture to the screen
		
		DrawTexture(*(myMan.currentTexture), myMan.posX, myMan.posY, myMan.color);
		node* transversal = list.head;
		node* toDelete = NULL;
		while(transversal != NULL){
			if (transversal->projectile->posY <= -GetScreenHeight() + missileTexture.height) {
				node* next = transversal->nextNode;
				deleteNode(&list, transversal);
				transversal = next;
			}
			else {
				transversal->projectile->posY -= transversal->projectile->speed * GetFrameTime();
				transversal->projectile->box.x = transversal->projectile->posX;
				transversal->projectile->box.y = transversal->projectile->posY;
				DrawTexture(transversal->projectile->texture, transversal->projectile->posX, transversal->projectile->posY,transversal->projectile->color);
				for (int i = 0; i < ENEMY_MNUMBER; i++){
					bool collision = CheckCollisionRecs(transversal->projectile->box,enemyShip[i].box);
					if (collision) {
						score += 10;
						enemyShip[i].reset(&enemyShip[i]);
						toDelete = transversal;
						break;
					}
				}
				if (toDelete != NULL){
					transversal = transversal->nextNode;
					deleteNode(&list,toDelete);
					toDelete = NULL;
				}
				else {
					transversal = transversal->nextNode;
				}
				
			}
		}
		for (int i = 0; i < ENEMY_MNUMBER; i++) {
			if (enemyShip[i].position.y >= GetScreenHeight() && lives > 0) {
				lives--;
				enemyShip[i].reset(&enemyShip[i]);
			}
			else {
				enemyShip[i].moveEnemy(&enemyShip[i]);
				DrawTexture(enemyShip[i].texture,enemyShip[i].position.x,enemyShip[i].position.y,enemyShip[i].color);
			}
		}
	
		
		// end the frame and get ready for the next one  (display frame, poll input, etc...)
		EndDrawing();
	}

	// cleanup
	// unload our texture so it can be cleaned up
	UnloadTexture(myMan.leftTexture);
	UnloadTexture(myMan.rightTexture);
	UnloadTexture(myMan.stillTexture);
	UnloadTexture(missileTexture);
	UnloadTexture(enemyTexture);
	UnloadTexture(backGround);
	list.freeList(&list);
	// destroy the window and cleanup the OpenGL context
	CloseWindow();
	return 0;
}