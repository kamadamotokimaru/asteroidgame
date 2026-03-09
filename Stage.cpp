#include "Base.h"
#include "Stage.h"
#include "Math2D.h"
#include "Player.h"
#include "globals.h"
#include <DxLib.h>
#include "Bullet.h"
#include "Input.h"
#include <vector>
#include "Enemy.h"
#include "ExplosionEffect.h"

namespace {
	const Vector2D START_POS = { WIN_WIDTH / 2,WIN_HEIGHT / 2 };
	const Vector2D START_VEL = { 0.0f,0.0f };
	const Vector2D START_DIR = { 0.0f,-1.0f };
	const float START_RADIUS = 30.0f;
	const float START_OMEGA = 2.0f;
	const unsigned int START_COLOR = GetColor(255, 0, 0);
	const unsigned int ENEMY_MAX = 100;
	const unsigned int ENEMY_NUM = 10;
	Player* player = nullptr;
	int stageState = 0;
	std::vector<Base*> objects;
	void AddObject(Base* obj) { objects.push_back(obj); }
	void UpdateAllObjects() { for (auto& obj : objects)obj->Update(); }
	void DrawAllObjects() { for (auto& obj : objects)obj->Draw(); }
}

Stage::Stage()
{

}

Stage::~Stage()
{

}

void Stage::Initialize() 
{
    objects.clear();
    stageState = 0;
    gameScore_ = 0;
	playerLife_ = 3;
	invincibleTimer_ = 180; 

    // ローカル変数ではなく、グローバル player に代入する
    player = new Player(START_POS, START_VEL, 
                        START_COLOR, START_DIR, START_RADIUS, START_OMEGA);
    player->SetCollisionRadius(PLAYER_COLLISION_RADIUS);
    AddObject(player);

    // 敵の生成
    for (int i = 0; i < ENEMY_NUM; i++) {
        Enemy* e = new Enemy(Enemy::Size::LARGE, 8);
        AddObject(e);
    }
}

void Stage::TitleUpdate()
{
	if (Input::IsKeyDown(KEY_INPUT_RETURN))
	{
		Initialize();
		stageState = 1;     
	}
}

void Stage::PlayUpdate()
{
	//プレイヤーvs敵の当たり判定
	Player_vs_Enemy();
	//敵vs弾の当たり判定
	Enemy_vs_Bullet();
	//賞味期限切れの球を消す
	DeleteBullet();
	//死んでる敵を消す
	DeleteEnemy();
	//死んでるエフェクトを消す
	DeleteEffect();
	//全てのオブジェクトを更新
	UpdateAllObjects();
	if (Input::IsKeyDown(KEY_INPUT_Z))
	{
		ShootBullet();
	}
}

void Stage::GameOverUpdate()
{
	if (Input::IsKeyDown(KEY_INPUT_RETURN))
	{
		stageState = 0;
	}
}

void Stage::TitleDraw()
{

	int fsize = GetFontSize();
	SetFontSize(80);
	int fThick = SetFontThickness(10);
	DrawString(WIN_WIDTH / 2 - 175, WIN_HEIGHT / 2 - 84, "ASTEROIDS", GetColor(255, 0, 0));
	DrawString(WIN_WIDTH / 2 - 180, WIN_HEIGHT / 2 - 80, "ASTEROIDS", GetColor(255, 255, 255));
	SetFontSize(30);
	int width = GetDrawStringWidth("PRESS ENTER KEY", -1);
	DrawString(WIN_WIDTH / 2 - width / 2,WIN_HEIGHT / 2 + 100,"PRESS ENTER KEY",GetColor(255, 255, 255));
}

void Stage::PlayDraw()
{
	DrawAllObjects();
	int fsize = GetFontSize();
	SetFontSize(fsize * 2);
	DrawFormatString(10, 10,GetColor(0, 255, 255),"SCORE:%llu",gameScore_);
	DrawFormatString(10, 60,GetColor(0, 255, 255),"LIFE:%d",playerLife_);
	SetFontSize(fsize);
}

void Stage::GameOverDraw()
{
	static int gTimer = 0;
	gTimer++;
	static bool colorFlag = false;
	if (gTimer >= 10)
	{
		colorFlag = !colorFlag;
		gTimer = 0;
	}
	unsigned int color = colorFlag ? GetColor(255, 0, 0) : GetColor(255, 255, 255);
	int fsize = GetFontSize();
	SetFontSize(80);
	SetFontThickness(10);
	DrawString(WIN_WIDTH / 2 - 175, WIN_HEIGHT / 2 - 84, "GAME OVAR", GetColor(255, 0, 0));
	DrawString(WIN_WIDTH / 2 - 180, WIN_HEIGHT / 2 - 80, "GAME OVAR", color);
	SetFontSize(30);
	int width = GetDrawStringWidth("PRESS ENTER TO TITLE", -1);
	DrawString(WIN_WIDTH / 2 - width / 2,WIN_HEIGHT / 2 + 100,"PRESS ENTER TO TITLE",GetColor(255, 255, 255));
}

void Stage::Update()
{
	if (invincibleTimer_ > 0)
	{
		invincibleTimer_--;
	}
	if (stageState == 0)
	{
		TitleUpdate();
	}
	else if (stageState == 1)
	{
		PlayUpdate();
		//プレイ中のアップデート処理
	}
	else if (stageState == 2)
	{
		GameOverUpdate();
	}
}

void Stage::Enemy_vs_Bullet() {
	std::vector<Enemy*> aliveEnemies;
	std::vector<Bullet*> aliveBullets;
	aliveEnemies.clear();aliveBullets.clear();
	for (auto& obj : objects) {
		if (obj->GetType() == OBJ_TYPE::ENEMY) { Enemy* e = (Enemy*)obj;if (e->IsAlive())aliveEnemies.push_back(e); }
		else if (obj->GetType() == OBJ_TYPE::BULLET) { Bullet* b = (Bullet*)obj;if (!b->IsDead())aliveBullets.push_back(b); }
	}
	for (auto& bullet : aliveBullets) {
		for (auto& enemy : aliveEnemies) {
			float dist = Math2D::Length(Math2D::Sub(bullet->GetPos(), enemy->GetPos()));
			if (dist < enemy->GetCollisionRadius()) {
				enemy->Dead();
				int sc[3] = { 20,50,100 };gameScore_ += sc[enemy->GetSize()];
				if (enemy->GetSize() != Enemy::Size::SMALL) {
					int num = GetRand(3) + 2;
					for (int i = 0;i < num;i++) {
						Enemy* e = nullptr;
						if (enemy->GetSize() == Enemy::Size::LARGE)e = new Enemy(Enemy::Size::MEDIUM, 8);
						else e = new Enemy(Enemy::Size::SMALL, 8);
						e->SetPos(enemy->GetPos());
						e->SetVel({ (float)(GetRand(200) - 100),(float)(GetRand(200) - 100) });
						AddObject(e);
					}
				}
				else {
					ExplosionEffect* effect = new ExplosionEffect(enemy->GetPos());
					effect->SetCharaColor(GetColor(161, 129, 42));
					AddObject(effect);
				}
				bullet->Dead();
			}
		}
	}
}

void Stage::Player_vs_Enemy()
{
	if (invincibleTimer_ > 0) return;

	for (auto& obj : objects)
	{
		if (obj->GetType() == OBJ_TYPE::ENEMY)
		{
			Enemy* e = (Enemy*)obj;

			float dist = Math2D::Length(
				Math2D::Sub(player->GetPos(), e->GetPos()));

			if (dist < player->GetCollisionRadius() + e->GetCollisionRadius())
			{
				playerLife_--;  
				invincibleTimer_ = 120; 

				if (playerLife_ <= 0)
				{
					stageState = 2;    
				}

				return; 
			}
		}
	}
}

void Stage::Draw()
{
	if (stageState == 0)
	{
		TitleDraw();
	}
	else if (stageState == 1)
	{
		PlayDraw();
	}
	else if (stageState == 2)
	{
		//ゲームオーバーの描画処理
		GameOverDraw();
	}
}

void Stage::Release()
{

}
void Stage::DeleteBullet() {
	for (auto& itr : objects) { 
		if (itr->GetType() == OBJ_TYPE::BULLET) { Bullet* b = (Bullet*)itr;
		if (b->IsDead()) { delete b;itr = nullptr; } } }
	for (auto it = objects.begin();it != objects.end();) { 
		if (*it == nullptr)it = objects.erase(it);else it++; }
}

void Stage::DeleteEnemy() {
	for (auto& itr : objects) { 
		if (itr->GetType() == OBJ_TYPE::ENEMY) { Enemy* b = (Enemy*)itr;
		if (!b->IsAlive()) { delete b;itr = nullptr; } } }
	for (auto it = objects.begin();it != objects.end();) { 
		if (*it == nullptr)it = objects.erase(it);else it++; }
}

void Stage::DeleteEffect()
{
	for (auto& itr : objects)
	{
		if (itr->GetType() == OBJ_TYPE::EFFECT)
		{
			delete itr;
			itr = nullptr;
		}
	}
	for (auto it = objects.begin(); it != objects.end(); )
	{
		if (*it == nullptr) it = objects.erase(it);
		else it++;
	}
}

void Stage::ShootBullet() {
	Vector2D pos = player->GetPos();
	Vector2D v = Math2D::Mul(player->GetDirVec(), 300.0f);
	unsigned int bcol = GetColor(255, 255, 255);
	float r = 2;
	float life = 2.0f;
	Bullet* b = new Bullet(pos, v, bcol, r, life);
	AddObject(b);
}