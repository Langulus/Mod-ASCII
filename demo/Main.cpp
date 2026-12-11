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
#include <Langulus/Scene.hpp>
#include <Langulus/Framerate.hpp>
#include <Langulus/Profiler.hpp>
#include <Langulus/Logger/HTML.hpp>

using namespace Langulus;
using Things::Thing;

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
   Things::ExecuteIn(**player, Flow::Code {R"(
      (.InputListener) create (
         Anticipator(Events::MouseMove, EventState::Point, {
            (.Langulus::Things::Instance) move (Yaw(?.x * 0.005), Pitch(?.y * 0.005))
         }),
         Anticipator(Keys::W, EventState::Hold, {
            (.Langulus::Things::Instance) move (Vec3(0, 0, 4), Relative)
         }),
         Anticipator(Keys::S, EventState::Hold, {
            (.Langulus::Things::Instance) move*-1 (Vec3(0, 0, 4), Relative)
         }),
         Anticipator(Keys::A, EventState::Hold, {
            (.Langulus::Things::Instance) move*-1 (Vec3(4, 0, 0), Relative)
         }),
         Anticipator(Keys::D, EventState::Hold, {
            (.Langulus::Things::Instance) move (Vec3(4, 0, 0), Relative)
         }),
         Anticipator(Keys::Space, EventState::Hold, {
            (.Langulus::Things::Instance) move (Vec3(0, 4, 0), Relative)
         }),
         Anticipator(Keys::LeftControl, EventState::Hold, {
            (.Langulus::Things::Instance) move*-1 (Vec3(0, 4, 0), Relative)
         })
      )
   )"});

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
   Things::ExecuteIn(**sun, Flow::Code {"(.Langulus::Things::Instance) move (Pitchd(45), Relative)"});
   Things::ExecuteIn(**sun, Flow::Code {"(.Langulus::Things::Instance) move (Yawd(90), Relative)"});
   // One radian per minute, in 16 ms Flow ticks.
   sun->Run(Flow::Code {"(?.Langulus::Things::Instance) move^1 (Yaw(0.016 / 60), Relative)"});

   auto lamp = root.CreateChild("Tower lamp");
   lamp->CreatePart<Things::Light>(Things::Light::Point, 1.75_real, Tags::Size {20_real},
      Tags::Color {Math::RGBA {255, 148, 66, 255}});
   // One unit above the ground floor, below the tower's upper platform.
   lamp->CreatePart<Things::Instance>(Tags::Place {-6.075_real, -2.65_real, -6.075_real});

   // Loop until quit                                                   
   Framerate<60> fps;
   while (root.Update(fps.GetDeltaTime()))
      fps.Tick();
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
