///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/CppAPI/Platform.hpp>
#include <Langulus/Math/Tags.hpp>
#include <Langulus/CppAPI/Graphics.hpp>
#include <Langulus/CppAPI/Physical.hpp>
#include <Langulus/CppAPI/Mesh.hpp>
#include <Langulus/CppAPI/Input.hpp>
#include <Langulus/Event.hpp>
#include <Langulus/Numbers/TAngle.hpp>
#include <Langulus/Framerate.hpp>
#include <Langulus/Profiler.hpp>
#include <Langulus/Logger/HTML.hpp>

using namespace Langulus;
using Things::Thing;

static void MoveInstance(Things::Instance* instance, auto&&... arguments) {
   auto move = Verbs::Move {LglsFwd(arguments)...}.In(instance);
   LglsAssert(move.Run(), "Couldn't move ASCII demo instance");
}

static void RunDemo() {
   // Create root entity                                                
   auto root = Thing::Root(
      "FTXUI",
      "ASCII",
      "FileSystem",
      "AssetsGeometry",
      "Physics",
      "InputSDL"
   );
   root.CreateParts<
      Things::Window,
      Things::Renderer,
      Things::Layer,
      Things::World,
      Things::InputGatherer
   >();

   // Create a player entity with controllable camera                   
   auto player = root.CreateChild("Player");
   player->CreatePart<Things::Camera>();
   auto listenerPart = player->CreatePart<Things::InputListener>();
   auto cameraPart = player->CreatePart<Things::Instance>(Tags::Place {0, 20, 20});
   LglsAssert(listenerPart and cameraPart, "Couldn't create ASCII demo camera controls");
   auto* camera = &cameraPart.As<Things::Instance>();
   struct MovementKey {
      RTTI::TMeta mKey;
      Math::Vec3 mDirection;
      bool mHeld = false;
   };
   MovementKey movementKeys[] {
      {MetaTagOf<Keys::W>(),           Math::Vec3 {Axes::Forward<Real>}},
      {MetaTagOf<Keys::S>(),           Math::Vec3 {Axes::Backward<Real>}},
      {MetaTagOf<Keys::A>(),           Math::Vec3 {Axes::Left<Real>}},
      {MetaTagOf<Keys::D>(),           Math::Vec3 {Axes::Right<Real>}},
      {MetaTagOf<Keys::Space>(),       Math::Vec3 {Axes::Up<Real>}},
      {MetaTagOf<Keys::LeftControl>(), Math::Vec3 {Axes::Down<Real>}}
   };
   listenerPart.As<Things::InputListener>().SetEventHandler([camera, &movementKeys](Things::EventQueue const& events) {
      if (events.Find(Things::EventSignature {MetaTagOf<Events::WindowUnfocus>(), EventState::Point})) {
         for (auto& key : movementKeys)
            key.mHeld = false;
         return;
      }

      if (const auto mouse = events.Find(Things::EventSignature {MetaTagOf<Events::MouseMove>(), EventState::Point})) {
         const auto payload = mouse.GetVal().GetPayload();
         const auto& delta = payload.As<Math::Vec2f>();
         constexpr Real radiansPerMouseUnit = 0.005_real;
         MoveInstance(camera, Math::Yaw {delta.x * radiansPerMouseUnit}, Math::Pitch {delta.y * radiansPerMouseUnit});
      }

      for (auto& key : movementKeys) {
         const auto begin = events.Find(Things::EventSignature {key.mKey, EventState::Begin});
         const auto end = events.Find(Things::EventSignature {key.mKey, EventState::End});
         if (begin or end)
            key.mHeld = begin and (not end
               or begin.GetVal().GetTimestamp() > end.GetVal().GetTimestamp());
      }
   });

   // Create a castle                                                   
   auto castle = root.CreateChild("Castle");
   castle->CreateParts<Things::Renderable>();
   castle->CreatePart<Things::Instance>(Tags::Size {450}, Tags::Place {0, -5, 0});
   castle->CreatePart<Things::Mesh>("castle.obj");

   // Create a directional light source                                 
   auto sun = root.CreateChild("Sun");
   sun->CreateParts<Things::Light>();
   auto sunPart = sun->CreatePart<Things::Instance>();
   LglsAssert(sunPart, "Couldn't create ASCII demo light instance");
   auto* sunInstance = &sunPart.As<Things::Instance>();
   const auto relative = MetaTagOf<Tags::Relative>();
   // Tilt toward the sun before setting its azimuth. Subsequent yaw keeps this elevation.
   MoveInstance(sunInstance, Math::Pitchd {45}, relative);
   MoveInstance(sunInstance, Math::Yawd {90}, relative);

   auto lamp = root.CreateChild("Tower lamp");
   lamp->CreatePart<Things::Light>(Things::Light::Point, 1.75_real, Tags::Size {20_real},
      Tags::Color {Math::RGBA {255, 148, 66, 255}});
   // One unit above the ground floor, below the tower's upper platform.
   lamp->CreatePart<Things::Instance>(Tags::Place {-6.075_real, -2.65_real, -6.075_real});

   // Loop until quit                                                   
   Framerate<60> fps;
   for (;;) {
      const auto dt = fps.GetDeltaTime();
      if (not root.Update(dt))
         break;

      Math::Vec3 direction;
      for (auto const& key : movementKeys) {
         if (key.mHeld)
            direction += key.mDirection;
      }
      if (not (direction == Math::Vec3 {})) {
         // Physics scales this movement by the next step's delta time.
         constexpr Real moveSpeed = 4;
         MoveInstance(camera, direction * moveSpeed, relative);
      }

      MoveInstance(sunInstance, Math::Yaw {dt.Seconds() / Time {60s}.Seconds()}, relative);
      fps.Tick();
   }
}

int main(int, char**) {
   LglsProfile();

   // Keep logging out of the console, including during scene teardown.
   Logger::ToHTML logFile {"ascii-demo.htm"};
   Logger::AttachRedirector(&logFile);
   RunDemo();
   Logger::DettachRedirector(&logFile);
   return 0;
}
