#pragma once
#include "AngryBirdController.h"
#include "Entity.h"
#include "Engine.h"
#include "RigidBody.h"
#include "Circle.h"
#include "Camera2D.h"
#include "BukiContainers.h"
#include "Button.h"
#include "Sprite.h"

#include <iostream>
#include <algorithm>

buki::AngryBirdController::AngryBirdController(Entity* _entity) : MonoBehaviour(_entity) {}

void buki::AngryBirdController::Start()
{
	anchor = World().FindEntityByName("anchor");
	anchorPos = anchor->Tm().GetPosition();
	aimingSoundHandle = Audio().LoadSound("/Audio/AngryBird/Sfx - Slingshot Streched.mp3");
	launchingSoundHandle = Audio().LoadSound("/Audio/AngryBird/Sfx - Globe Bird Launch 3.mp3");
	AddCollisionSound("/Audio/AngryBird/Sfx - Globe Bird Hit 1.mp3");
	AddCollisionSound("/Audio/AngryBird/Sfx - Globe Bird Hit 2.mp3");
	AddCollisionSound("/Audio/AngryBird/Sfx - Globe Bird Hit 3.mp3");

	for (auto* e : World().GetEntitiesInWorld())
	{
		if (e->GetComponent<Button>())
		{
			buttonsInScene.push_back(e->GetComponent<Button>());
		}
	}


}

void buki::AngryBirdController::Destroy()
{
}

void buki::AngryBirdController::FixedUpdate(const float dt)
{
}

void buki::AngryBirdController::Update(const float dt)
{
	bool UIHovered = false;
	for (Button* button : buttonsInScene)
	{
		if (button->IsHovered())
		{
			UIHovered = true;
			break;
		}
	}

	if (Engine::Get().GetTimeScale() == 0.0f) return;
	Vector2 mousePos;
	Input().GetMousePositionWorld(&mousePos.x, &mousePos.y);
	auto& t = m_Entity->Tm();
	Vector2 birdPos = t.GetPosition();
	float birdRadius = t.GetSize().x;
	std::vector<Entity*> entities;
	if (Input().IsMouseButtonDown(0) && !UIHovered)
	{
		if (!thrown) // ENTER AIMING
		{
			aiming = true;
			thrown = true;
			clickPos = mousePos;
			Audio().PlaySFX(aimingSoundHandle);
		}
		else // LEFT MOUSE WHEN THROWN
		{
			Reset();
			thrown = false;
		}
	}
	if (aiming)
	{
		if (Input().IsMouseButtonUp(0))
		{
			if (aiming) // THROW
			{
				aiming = false;
				clickPos = { 0.0f,0.0f };
				Throw(anchorPos - birdPos);
			}
		}
		else
		{
			Vector2 offset = clickPos - mousePos;
			if (offset.Length() > shotLength) offset = offset.GetNormalized() * shotLength;
			Vector2 slignPos = anchorPos - offset;
			t.SetPosition(slignPos);
		}
	}
	else if (thrown) // While Is Thrown
	{
		//timeInAir += dt;
		//Sprite* sprite = m_Entity->GetComponent<Sprite>();
		//Color color = sprite->GetColor();
		//RigidBody* rb = m_Entity->GetComponent<RigidBody>();
		//Circle* circle = m_Entity->GetComponent<Circle>();
		//Vector2 vel = rb->GetVelocity();
		//float colorValuesX = std::clamp(abs(vel.x / 10), 0.3f, 0.8f);
		//float colorValuesY = std::clamp(abs(vel.y / 5), 0.3f, 0.8f);
		//color.r = colorValuesY;
		//color.g = colorValuesY;
		//color.b = colorValuesY;
		//color.a = colorValuesX;

		//sprite->SetColor(color);

		//Vector2 scale = m_Entity->Tm().GetScale();
		//scale.x += timeInAir / 1000;
		//scale.y += timeInAir / 1000;
		//circle->def.density += scale.x;
		//m_Entity->SetScale(scale);
	}
}

void buki::AngryBirdController::OnCollisionEnter(Entity* other)
{
	if (other == nullptr) return;
	RigidBody* rbA = other->GetComponent<RigidBody>();
	RigidBody* rbB = m_Entity->GetComponent<RigidBody>();
	if (rbA)
	{
		Vector2 velA = rbA->GetVelocity();
		Vector2 velB = rbB->GetVelocity();
		float massA = rbA->GetMass();
		float massB = rbB->GetMass();
		Vector2 vel = velA - velB;
		float mass = massA + massB;
		float dmg = (vel.Length() * mass);
		if (dmg > soundDamageThreshold)
		{
			PlayCollisionSound();
		}
	}
}

void buki::AngryBirdController::OnCollisionExit(Entity* other)
{
}

void buki::AngryBirdController::OnCollisionHit(Entity* other)
{

}

void buki::AngryBirdController::OnSensorEnter(Entity* other)
{
}

void buki::AngryBirdController::OnSensorExit(Entity* other)
{
}

void buki::AngryBirdController::OnSet()
{
}

void buki::AngryBirdController::Throw(const Vector2 _v)
{
	m_Entity->ActivatePhysics();
	Physics().LinearImpulse(m_Entity, _v * forceMultiplier, true);
	Audio().PlaySFX(launchingSoundHandle);
}

void buki::AngryBirdController::Reset()
{
	m_Entity->DeactivatePhysics();
	auto& t = m_Entity->Tm();
	t.SetPosition(anchorPos);
	t.SetRotation(0.0f);
	timeInAir = 0.0f;
}

void buki::AngryBirdController::AddCollisionSound(const std::string& sound)
{
	size_t id = buki::Engine::Get().Audio().LoadSound(sound);
	collisionSounds.push_back(id);
}

void buki::AngryBirdController::PlayCollisionSound()
{
	if (collisionSounds.empty()) return;

	int index = rand() % collisionSounds.size();
	Audio().PlaySFX(collisionSounds[index]);
}