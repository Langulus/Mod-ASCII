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
   listenerPart.As<Things::InputListener>().SetEventHandler([camera](Things::EventQueue const& events) {
      if (const auto mouse = events.Find(Things::EventSignature {MetaTagOf<Events::MouseMove>(), EventState::Point})) {
         const auto payload = mouse.GetVal().GetPayload();
         const auto& delta = payload.As<Math::Vec2f>();
         constexpr Real radiansPerMouseUnit = 0.005_real;
         MoveInstance(camera, Math::Yaw {delta.x * radiansPerMouseUnit}, Math::Pitch {delta.y * radiansPerMouseUnit});
      }

      const auto moveOnPress = [&](RTTI::TMeta key, Math::Vec4 const& direction) {
         if (events.Find(Things::EventSignature {key, EventState::Begin}))
            MoveInstance(camera, Math::Vec3 {direction} * 4, MetaTagOf<Tags::Relative>());
      };
      moveOnPress(MetaTagOf<Keys::W>(), Axes::Forward<Real>);
      moveOnPress(MetaTagOf<Keys::S>(), Axes::Backward<Real>);
      moveOnPress(MetaTagOf<Keys::A>(), Axes::Left<Real>);
      moveOnPress(MetaTagOf<Keys::D>(), Axes::Right<Real>);
      moveOnPress(MetaTagOf<Keys::Space>(), Axes::Up<Real>);
      moveOnPress(MetaTagOf<Keys::LeftControl>(), Axes::Down<Real>);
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
   // Start from a unit rotation instead of treating the light direction as a quaternion.
   MoveInstance(sunInstance, Math::Yaw {Math::PI<Real> / 2}, Math::Pitch {-Math::PI<Real> / 4}, relative);

   // Loop until quit                                                   
   Framerate<60> fps;
   for (;;) {
      const auto dt = fps.GetDeltaTime();
      if (not root.Update(dt))
         break;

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
