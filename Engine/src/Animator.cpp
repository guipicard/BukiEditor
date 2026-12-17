#include "Animator.h"
#include "Entity.h"
#include "Engine.h"

namespace buki
{
	Animator::Animator(Entity* entity)
		: Component(entity)
	{
	}

	void Animator::Start()
	{
		m_StateMachine.SetAsset(&m_Asset);
		m_StateMachine.SetPlayer(&m_Player);

		LoadAsset();

		if (params.playOnStart)
		{
			m_StateMachine.Start();
		}
	}

	void Animator::Initialize()
	{
		if (LoadAsset())
		{
			m_StateMachine.Start();
		}
	}

	void Animator::Refresh()
	{
		if (LoadAsset())
		{
			m_StateMachine.Start();
		}
	}

	bool Animator::LoadAsset()
	{
		if (params.animationPath.empty() || m_LoadedAnimationPath == params.animationPath)
		{
			return false;
		}

		if (!m_Asset.LoadFromFile(params.animationPath))
		{
			return false;
		}

		m_LoadedAnimationPath = params.animationPath;
		m_StateMachine.SetAsset(&m_Asset);
		m_StateMachine.SetPlayer(&m_Player);
		return true;
	}

	void Animator::SetAnimationPath(const std::string& path)
	{
		if (params.animationPath == path)
		{
			return;
		}

		params.animationPath = path;
		MarkDirty();
	}

	void Animator::Draw(float alpha)
	{
		const Transform& transform = m_Entity->Tm();
		const Vector2 position = transform.GetPosition();
		const Vector2 scale = transform.GetScale().GetAbs();

		const RectF destRect{ position.x, position.y, m_Size.x * scale.x, m_Size.y * scale.y };
		m_Player.Draw(alpha, destRect);
	}

	void Animator::Destroy()
	{
		m_Player.Stop();
	}

	void Animator::SetAnimationAsset(AnimationAsset* asset)
	{
		if (asset == nullptr)
			return;

		m_Asset = *asset;
		m_LoadedAnimationPath = params.animationPath;

		m_StateMachine.SetAsset(&m_Asset);
		m_StateMachine.SetPlayer(&m_Player);

		m_StateMachine.Start();
	}

	void Animator::Play()
	{
		m_StateMachine.Start();
	}

	void Animator::Stop()
	{
		m_Player.Stop();
	}

	void Animator::SetFlipX(bool flipX)
	{
		m_Player.SetFlipX(flipX);
	}

	void Animator::SetBool(const std::string& name, bool value)
	{
		m_StateMachine.SetBool(name, value);
	}

	void Animator::SetInt(const std::string& name, int value)
	{
		m_StateMachine.SetInt(name, value);
	}

	void Animator::SetFloat(const std::string& name, float value)
	{
		m_StateMachine.SetFloat(name, value);
	}

	void Animator::SetString(const std::string& name, const std::string& value)
	{
		m_StateMachine.SetString(name, value);
	}

	void Animator::Update(float dt)
	{
		m_StateMachine.Update();
		m_Player.Update(dt * params.speed);
	}

	const SpriteFrame* Animator::GetCurrentFrame()
	{
		return m_Player.GetCurrentFrame();
	}

	bool Animator::IsPlaying() const
	{
		return m_Player.IsPlaying();
	}

	bool buki::Animator::TryGetWorldBounds(OrientedBox& out) const
	{
		if (m_Entity == nullptr)
			return false;

		const Vector2 scale = m_Entity->Tm().GetScale().GetAbs();

		out.center = m_Entity->Tm().GetPosition();
		out.halfSize = Vector2{ m_Size.x * scale.x * 0.5f, m_Size.y * scale.y * 0.5f };
		out.rotation = 0.0f;
		return true;
	}
}