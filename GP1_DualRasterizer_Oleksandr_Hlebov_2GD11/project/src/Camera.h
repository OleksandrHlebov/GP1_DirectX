#pragma once
#include <cassert>
#include <SDL_keyboard.h>
#include <SDL_mouse.h>

#include "pch.h"

namespace dae
{
	struct Camera
	{
		Camera() = default;

		Camera(const Vector3& _origin, float _fovAngle, float _aspectRatio) :
			origin{ _origin },
			fovAngle{ _fovAngle },
			aspectRatio{ _aspectRatio }
		{
		}


		Vector3 origin{};
		float fovAngle{ 90.f };
		float fov{ tanf((fovAngle * TO_RADIANS) / 2.f) };
		float aspectRatio{};

		float znear{ 1.f };
		float zfar{ 100.f };

		Vector3 forward{ Vector3::UnitZ };
		Vector3 up{ Vector3::UnitY };
		Vector3 right{ Vector3::UnitX };

		float totalPitch{};
		float totalYaw{};

		Matrix invViewMatrix{};
		Matrix viewMatrix{};
		Matrix projectionMatrix{};

		float movementSpeed{ 25.f };
		float rotationSensitivity{ 0.01f };

		void Initialize(float _fovAngle = 90.f, Vector3 _origin = { 0.f,0.f,0.f }, float aspectRatio = 1.f)
		{
			fovAngle = _fovAngle;
			fov = tanf((fovAngle * TO_RADIANS) / 2.f);
			this->aspectRatio = aspectRatio;
			origin = _origin;

			CalculateProjectionMatrix(); //Try to optimize this - should only be called once or when fov/aspectRatio changes
		}

		void CalculateViewMatrix()
		{
			//TODO W1
			//ONB => invViewMatrix
			//Inverse(ONB) => ViewMatrix
			right = Vector3::Cross(Vector3::UnitY, forward).Normalized();
			up = Vector3::Cross(forward, right).Normalized();

			Vector4 xAxis{ right.x, right.y, right.z, 0 };
			Vector4 yAxis{ up.x, up.y, up.z, 0 };
			Vector4 zAxis{ forward.x, forward.y, forward.z, 0 };
			Vector4 t{ origin.x, origin.y, origin.z, 1 };

			invViewMatrix = Matrix{ xAxis, yAxis, zAxis, t };
			viewMatrix = Matrix::Inverse(invViewMatrix);
			//ViewMatrix => Matrix::CreateLookAtLH(...) [not implemented yet]
			//DirectX Implementation => https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxmatrixlookatlh
		}

		void CalculateProjectionMatrix()
		{
			//TODO W3
			projectionMatrix =
			{
				Vector4{ 1 / (aspectRatio * fov), .0f		, .0f						  , .0f },
				Vector4{ .0f					, 1 / (fov) , .0f						  , .0f },
				Vector4{ .0f					, .0f		, zfar / (zfar - znear)		  , 1.f },
				Vector4{ .0f					, .0f		, -(zfar * znear) / (zfar - znear), .0f }
			};
			//ProjectionMatrix => Matrix::CreatePerspectiveFovLH(...) [not implemented yet]
			//DirectX Implementation => https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxmatrixperspectivefovlh
		}

		void Update(const Timer* pTimer)
		{
			const float deltaTime = pTimer->GetElapsed();

			//Keyboard Input
			const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);
			const float boost{ movementSpeed * 4 };
			const float actualSpeed{ (pKeyboardState[SDL_SCANCODE_LSHIFT]) * boost + movementSpeed };
			//Mouse Input
			int mouseX{}, mouseY{};
			const uint32_t mouseState = SDL_GetRelativeMouseState(&mouseX, &mouseY);

			if (pKeyboardState[SDL_SCANCODE_W])
			{
				origin += forward * actualSpeed * deltaTime;
			}
			if (pKeyboardState[SDL_SCANCODE_S])
			{
				origin += -forward * actualSpeed * deltaTime;
			}
			if (pKeyboardState[SDL_SCANCODE_D])
			{
				origin += right * actualSpeed * deltaTime;
			}
			if (pKeyboardState[SDL_SCANCODE_A])
			{
				origin += -right * actualSpeed * deltaTime;
			}
			if (pKeyboardState[SDL_SCANCODE_Q])
			{
				origin += -up * actualSpeed * deltaTime;
			}
			if (pKeyboardState[SDL_SCANCODE_E])
			{
				origin += up * actualSpeed * deltaTime;
			}

			if (mouseState & SDL_BUTTON_LMASK && mouseState & SDL_BUTTON_RMASK)
			{
				if (mouseY > FLT_EPSILON)
					origin += up * actualSpeed * deltaTime;

				if (mouseY < -FLT_EPSILON)
					origin -= up * actualSpeed * deltaTime;
			}
			else
			if (mouseState & SDL_BUTTON_LMASK)
			{
				if (mouseY > FLT_EPSILON)
					origin += -forward * actualSpeed * deltaTime;

				if (mouseY < -FLT_EPSILON)
					origin += forward * actualSpeed * deltaTime;

				if (mouseX > 1)
					totalYaw -= mouseX * rotationSensitivity;

				if (mouseX < -1)
					totalYaw -= mouseX * rotationSensitivity;

				if (mouseX)
				{
					Matrix rotation{ Matrix::CreateRotation(totalPitch, totalYaw, 0) };
					forward = rotation.TransformVector(Vector3::UnitZ).Normalized();
				}
			}
			else 
			if (mouseState & SDL_BUTTON_RMASK)
			{
				if (mouseY > 0)
					totalPitch -= mouseY * rotationSensitivity;

				if (mouseY < 0)
					totalPitch -= mouseY * rotationSensitivity;

				if (mouseX > 0)
					totalYaw += mouseX * rotationSensitivity;

				if (mouseX < 0)
					totalYaw += mouseX * rotationSensitivity;

				if (mouseX || mouseY)
				{
					// clamp the pitch to lock vertical camera rotation not to go overboard
					totalPitch = std::clamp(totalPitch, -PI_DIV_2 + FLT_EPSILON, PI_DIV_2 - FLT_EPSILON);
					Matrix rotation{ Matrix::CreateRotation(totalPitch, totalYaw, 0) };
					forward = rotation.TransformVector(Vector3::UnitZ).Normalized();
				}
			}

			//Update Matrices
			CalculateViewMatrix();
		}
	};
}
