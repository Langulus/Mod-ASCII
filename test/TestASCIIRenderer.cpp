///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/Time.hpp>
#include <Langulus/CppAPI/Platform.hpp>
#include <Langulus/Math/Tags.hpp>
#include <Langulus/CppAPI/Graphics.hpp>
#include <Langulus/CppAPI/Physical.hpp>
#include <Langulus/CppAPI/Mesh.hpp>
#include <Langulus/CppAPI/Image.hpp>
#include <Langulus/Verbs/Interpret.hpp>
#include <Langulus/Verbs/Compare.hpp>
#include <Langulus/Verbs/Move.hpp>
#include <Langulus/Testing.hpp>
#include <Langulus/Allocator.hpp>
#include <Langulus/Primitives/TBox.hpp>
#include <Langulus/Logger/HTML.hpp>
#include "../source/inner/ASCIIEdges.hpp"
#include "../source/inner/ASCIIShadows.hpp"
#include <vector>

using namespace Langulus;
using Things::Thing;

TEST_CASE("Shadow maps distinguish blocked receivers from lit surfaces") {
   using namespace Langulus::ASCIIRaster;
   ShadowMap map;
   const auto projection = DirectionalShadowProjection(Math::Vec3 {0, 0, 1}, [](auto&& corner) {
      corner(Math::Vec4 {-2, -2, -4, 1});
      corner(Math::Vec4 {2, 2, 4, 1});
   });
   map.Clear(ShadowMap::DirectionalSize, projection);
   map.Draw({projection * Math::Vec4 {-1, -1, 2, 1},
      projection * Math::Vec4 {1, -1, 2, 1}, projection * Math::Vec4 {0, 1, 2, 1}});
   CHECK(map.Visibility({0, 0, 0, 1}) == 0);
   CHECK(map.Visibility({0, 0, 2, 1}) == 1);
   CHECK(map.Visibility({0, 0, 3, 1}) == 1);
   CHECK(map.Visibility({1.5f, 0, 0, 1}) == 1);

   const Math::Vec3 origin {3, -2, 5};
   const Math::Vec3 directions[] {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
      {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
   for (size_t face = 0; face < std::size(directions); ++face) {
      CAPTURE(face);
      const auto direction = directions[face];
      REQUIRE(ShadowCubeFace(direction) == face);
      const auto cube = ShadowCubeProjection(origin, 8, face);
      map.Clear(ShadowMap::PointFaceSize, cube);
      const Math::Vec3 u = face < 2 ? Math::Vec3 {0, 0, 1} : Math::Vec3 {1, 0, 0};
      const Math::Vec3 v = direction.Cross(u);
      const Math::Vec3 center = origin + direction * 2;
      map.Draw({cube * Math::Vec4 {center - u - v, 1},
         cube * Math::Vec4 {center + u - v, 1}, cube * Math::Vec4 {center + v, 1}});
      CHECK(map.Visibility({origin + direction * 4, 1}) == 0);
      CHECK(map.Visibility({center, 1}) == 1);
      CHECK(map.Visibility({origin + direction * 4 + u * 3, 1}) == 1);
   }
}

static Token StencilGlyph(
   std::array<float, 9> const& depth, float clear, auto const& color
) {
   return Langulus::ASCII::EdgeGlyph(depth, clear, color, [&](int x, int y) -> std::optional<float> {
      if (std::abs(x) > 1 or std::abs(y) > 1)
         return {};
      return depth[(y + 1) * 3 + x + 1];
   });
}

TEST_CASE("Edge glyphs supplement geometry without duplicating visible color boundaries") {
   constexpr float near = 0.995f, far = 0.9952f, clear = 1.0f;
   const auto gray = [](int) { return Math::RGBAf {0.4f, 0.4f, 0.4f, 1.0f}; };
   const auto glyph = [&](std::array<float, 9> const& depth) {
      return StencilGlyph(depth, clear, gray);
   };

   const std::array step {near, near, far, near, near, far, near, near, far};
   CHECK(glyph(step) == "│");
   CHECK(glyph({near, far, far, near, far, far, near, far, far}) == " ");
   CHECK(glyph({far, far, far, near, near, near, near, near, near}) == "─");
   CHECK(glyph({near, far, far, near, near, far, near, near, near}) == "╲");
   CHECK(glyph({far, far, near, far, near, near, near, near, near}) == "╱");
   CHECK(glyph({clear, clear, clear, clear, near, near, clear, near, near}) == "┌");
   CHECK(glyph({clear, clear, clear, near, near, clear, near, near, clear}) == "┐");
   CHECK(glyph({clear, near, near, clear, near, near, clear, clear, clear}) == "└");
   CHECK(glyph({near, near, far, near, near, far, far, far, far}) == "┘");
   CHECK(glyph({near, clear, clear, near, clear, clear, near, clear, clear}) == " ");

   CHECK(glyph({near, far, near, near, far, near, near, far, near}) == "│");
   CHECK(glyph({0.982f, 0.985f, 0.988f,
                0.984f, 0.987f, 0.990f,
                0.986f, 0.989f, 0.992f}) == " ");

   const auto distinctHue = [](int index) {
      return index % 3 == 2 ? Math::RGBAf {0, 0.4f, 0, 1} : Math::RGBAf {0.4f, 0, 0, 1};
   };
   CHECK(StencilGlyph(step, clear, distinctHue) == " ");
}

TEST_CASE("Edge glyphs connect ends, junctions and inside corners") {
   constexpr float n = 0.995f, f = 0.9952f, clear = 1.0f;
   const auto gray = [](int) { return Math::RGBAf {0.4f, 0.4f, 0.4f, 1.0f}; };
   const auto glyph = [&](std::array<float, 9> const& depth) {
      return StencilGlyph(depth, clear, gray);
   };

   CHECK(glyph({f, n, f, f, n, f, f, f, f}) == "╵");
   CHECK(glyph({f, f, f, f, n, n, f, f, f}) == "╶");
   CHECK(glyph({f, f, f, f, n, f, f, n, f}) == "╷");
   CHECK(glyph({f, f, f, n, n, f, f, f, f}) == "╴");
   CHECK(glyph({f, n, f, f, n, n, f, n, f}) == "├");
   CHECK(glyph({f, 0.99496f, f, f, n, 0.99502f, f, 0.99504f, f}) == "├");
   CHECK(glyph({f, f, f, n, n, n, f, n, f}) == "┬");
   CHECK(glyph({f, n, f, n, n, f, f, n, f}) == "┤");
   CHECK(glyph({f, n, f, n, n, n, f, f, f}) == "┴");
   CHECK(glyph({f, n, f, n, n, n, f, n, f}) == "┼");
   CHECK(glyph({n, f, n, f, n, f, n, f, n}) == "╳");
   CHECK(glyph({0.99504f, f, n, f, n, f, n, f, 0.99504f}) == "⤫");
   CHECK(glyph({f, f, f, f, n, f, f, f, f}) == " ");

   const auto visibleRidge = [](int index) {
      return index == 1 or index == 4
         ? Math::RGBAf {0.4f, 0.4f, 0.4f, 1.0f}
         : Math::RGBAf {0.1f, 0.1f, 0.1f, 1.0f};
   };
   CHECK(StencilGlyph({f, n, f, f, n, f, f, f, f}, clear, visibleRidge) == " ");
}

TEST_CASE("Long depth edges place glyph strokes within the cell") {
   const auto glyph = [](int x, int y, auto const& inside, bool highContrast = false,
      bool clipLeft = false
   ) {
      constexpr float near = 0.995f, far = 0.996f;
      const auto sample = [&](int dx, int dy) {
         return inside(x + dx, y + dy) ? near : far;
      };
      std::array<float, 9> depth;
      for (int i = 0; i < 9; ++i)
         depth[i] = sample(i % 3 - 1, i / 3 - 1);
      return Langulus::ASCII::EdgeGlyph(depth, 1.0f, [&](int index) {
         const float gray = highContrast and depth[index] == far ? 0.1f : 0.4f;
         return Math::RGBAf {gray, gray, gray, 1};
      }, [&](int dx, int dy) -> std::optional<float> {
         if (clipLeft and x + dx < 0)
            return {};
         return sample(dx, dy);
      });
   };

   const auto gentle = [](int x, int y) { return y <= std::floor(x / 7.0f); };
   CHECK(glyph(0, 0, gentle) == "‾");
   CHECK(glyph(1, 0, gentle) == "⎺");
   CHECK(glyph(2, 0, gentle) == "⎻");
   CHECK(glyph(3, 0, gentle) == "-");
   CHECK(glyph(4, 0, gentle) == "⎼");
   CHECK(glyph(5, 0, gentle) == "⎽");
   CHECK(glyph(6, 0, gentle) == "_");
   CHECK(glyph(3, 1, gentle) == " ");
   CHECK(glyph(3, 0, gentle, true) == " ");

   const auto steep = [](int x, int y) { return x <= std::floor(y / 3.0f); };
   CHECK(glyph(0, 0, steep) == "⎸");
   CHECK(glyph(0, 1, steep) == "|");
   CHECK(glyph(0, 2, steep) == "⎹");
   CHECK(glyph(0, 0, [](int x, int y) { return y <= std::floor(0.6f * x); }) == "⟍");
   CHECK(glyph(0, 0, [](int x, int y) { return y <= std::floor(-0.6f * x); }) == "⟋");

   const auto shallow = [](int x, int y) { return 20 * y <= 9 * x; };
   const auto oblique = [](int x, int y) { return 5 * y <= 4 * x; };
   const auto reflected = [](int x, int y) { return 5 * y <= -4 * x; };
   for (int x = 0; x < 20; ++x) {
      const auto scanline = glyph(x, 9 * x / 20, shallow);
      CHECK_FALSE(scanline.empty());
      CHECK(Token {"‾⎺⎻-⎼⎽_"}.find(scanline) != Token::npos);
      CHECK(glyph(x, 4 * x / 5, oblique) == "⟍");
      CHECK(glyph(x, -(4 * x + 4) / 5, reflected) == "⟋");
   }

   // Just beyond a family cutoff, short traces only see the extra step at
   // some staircase phases. A straight contour should not switch there.
   const auto almostHalf = [](int x, int y) { return 101 * y <= -51 * x; };
   const auto almostDiagonal = [](int x, int y) { return 101 * y <= 81 * x; };
   const auto almostVertical = [](int x, int y) { return 101 * x <= 68 * y; };
   for (int i = 0; i < 101; ++i) {
      CAPTURE(i);
      CHECK(glyph(i, -(51 * i + 100) / 101, almostHalf) == "⟋");
      CHECK(glyph(i, 81 * i / 101, almostDiagonal) == "╲");
      CHECK(glyph(68 * i / 101, i, almostVertical) == "╲");
   }
   CHECK(glyph(2, -2, almostHalf, false, true) == "⟋");
}

TEST_CASE("A silhouette draws one contour without mistaking it for a row of corners") {
   const auto glyph = [](int x, int y, auto const& getDepth) {
      const auto sample = [&](int dx, int dy) {
         return getDepth(x + dx, y + dy);
      };
      std::array<float, 9> depth;
      for (int i = 0; i < 9; ++i)
         depth[i] = sample(i % 3 - 1, i / 3 - 1);
      return Langulus::ASCII::EdgeGlyph(depth, 1.0f, [](int) {
         return Math::RGBAf {0.4f, 0.4f, 0.4f, 1.0f};
      }, [&](int dx, int dy) -> std::optional<float> { return sample(dx, dy); });
   };

   for (const auto near : {0.96f, 0.995f}) {
      const auto diagonal = [=](int x, int y) { return x >= y ? near : 1.0f; };
      for (int y = -2; y <= 2; ++y) {
         CHECK(glyph(y, y, diagonal) == "╲");
         CHECK(glyph(y + 1, y, diagonal) == " ");
      }
   }

   const auto curved = [](int x, int) { return x >= 6 ? 1.0f : 0.9f + 0.001f * x * x; };
   for (int x = 1; x < 5; ++x)
      CHECK(glyph(x, 0, curved) == " ");
   CHECK(glyph(5, 0, curved) == "│");

   const auto notch = [](int dx, int dy) {
      return [=](int x, int y) { return x * dx > 0 and y * dy > 0 ? 1.0f : 0.96f; };
   };
   CHECK(glyph(0, 0, notch(-1, -1)) == "╯");
   CHECK(glyph(0, 0, notch( 1, -1)) == "╰");
   CHECK(glyph(0, 0, notch(-1,  1)) == "╮");
   CHECK(glyph(0, 0, notch( 1,  1)) == "╭");
}

TEST_CASE("Outline ink blends toward the surface at greater view depth") {
   const Math::RGBAf dark {0.2f, 0.3f, 0.4f, 1.0f};
   const auto near = Langulus::ASCII::EdgeForeground(dark, 5);
   const auto far = Langulus::ASCII::EdgeForeground(dark, 160);
   const auto distant = Langulus::ASCII::EdgeForeground(dark, 400);
   CHECK(near.r - dark.r > 0.6f);
   CHECK(far.r > dark.r);
   CHECK(far.r - dark.r < (near.r - dark.r) * 0.05f);
   CHECK(distant.r - dark.r < (far.r - dark.r) / 4);

   const Math::RGBAf light {0.8f, 0.7f, 0.6f, 1.0f};
   CHECK(Langulus::ASCII::EdgeForeground(light, 5).r < Langulus::ASCII::EdgeForeground(light, 160).r);
   CHECK(Langulus::ASCII::EdgeForeground(light, 160).r < light.r);
}


SCENARIO("Renderer creation inside a window") {
   // Suppress any logging messages, so that we don't interfere with    
   // the ASCII renderer in the console. Instead, redirect all logging  
   // to an external HTML file.                                         
   Logger::ToHTML logFile {"ascii-test1.htm"};
   Logger::AttachRedirector(&logFile);
   static MemoryState memoryState;

   GIVEN("Init and shutdown cycles") {
      for (int repeat = 0; repeat != 10; ++repeat) {
         REQUIRE(memoryState.Assert());
         // Create root entity                                          
         auto root = Thing::Root<false>("FTXUI", "ASCII");
         
         WHEN("A renderer is created via abstractions") {
            auto window = root.CreatePart<Things::Window>();
            auto renderer = root.CreatePart<Things::Renderer>();
            root.DumpHierarchy();
               
            REQUIRE(window);
            REQUIRE(window.IsSparse());
            REQUIRE(window.CastsTo<Things::Window>());

            REQUIRE(renderer);
            REQUIRE(renderer.IsSparse());
            REQUIRE(renderer.CastsTo<Things::Renderer>());

            REQUIRE(root.GetParts().GetCount() == 2);
         }

      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         WHEN("A renderer is created via tokens") {
            auto window = root.CreatePartToken("Things::Window");
            auto renderer = root.CreatePartToken("Things::Renderer");
            root.DumpHierarchy();
               
            REQUIRE(window);
            REQUIRE(window.IsSparse());
            REQUIRE(window.CastsTo<Things::Window>());

            REQUIRE(renderer);
            REQUIRE(renderer.IsSparse());
            REQUIRE(renderer.CastsTo<Things::Renderer>());

            REQUIRE(root.GetParts().GetCount() == 2);
         }
      #endif

      }
   }

   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
   Logger::DettachRedirector(&logFile);
}

SCENARIO("Drawing an empty window") {
   // Suppress any logging messages, so that we don't interfere with    
   // the ASCII renderer in the console. Instead, redirect all logging  
   // to an external HTML file.                                         
   Logger::ToHTML logFile {"ascii-test2.htm"};
   Logger::AttachRedirector(&logFile);
   static MemoryState memoryState;

   GIVEN("A window with a renderer") {
      // Create the scene                                               
      auto root = Thing::Root<false>("FTXUI", "ASCII");
      root.CreateParts<Things::Window, Things::Renderer>();

      static MemoryState memoryState2;

      WHEN("Update cycles") {
         for (int repeat = 0; repeat != 10; ++repeat) {
            // Update the scene                                         
            root.Update(16ms);

            // And interpret the scene as an image, i.e. taking a       
            // screenshot                                               
            Verbs::Interpret interpret(MetaDataOf<Things::Image*>());
            interpret.In(&root).Run();

            REQUIRE(root.GetParts().GetCount() == 2);
            REQUIRE_FALSE(root.HasParts<Things::Image>());
            REQUIRE(interpret.IsDone());
            REQUIRE(interpret->GetCount() == 1);
            REQUIRE(interpret->IsSparse());
            REQUIRE(interpret->template CastsTo<Things::Image>());

            Verbs::Compare compare {Piecewise, Colors::Red};
            interpret.Then(compare);

            REQUIRE(compare.IsDone());
            REQUIRE(compare->GetCount() == 1);
            REQUIRE(not compare->IsSparse());
            REQUIRE(compare.GetOutput() == Compared::Equal);

            root.DumpHierarchy();

            // Check for memory leaks after each update cycle           
            REQUIRE(memoryState2.Assert());
         }
      }
   }

   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
   Logger::DettachRedirector(&logFile);
}

SCENARIO("Drawing solid polygons") {
   // Suppress any logging messages, so that we don't interfere with    
   // the ASCII renderer in the console. Instead, redirect all logging  
   // to an external HTML file.                                         
   Logger::ToHTML logFile {"ascii-test3.htm"};
   Logger::AttachRedirector(&logFile);
   static MemoryState memoryState;

   GIVEN("A window with a renderer") {
      // Create the scene                                               
      auto root = Thing::Root<false>(
         "FTXUI",
         "ASCII",
         "FileSystem",
         "AssetsGeometry",
         "Physics"
      );
      root.CreateParts<Things::Window, Things::Renderer, Things::Layer, Things::World>();

      auto rect = root.CreateChild(Tags::Size {10, 5}, "Rectangles");
      rect->CreatePart<Things::Renderable>();
      rect->CreatePart<Things::Mesh>(Math::Box2 {});
      REQUIRE(rect->CreatePart<Things::Instance>(Tags::Place(10, 10), Colors::Black)
         .As<Things::Instance>().GetColor() == Colors::Black);
      REQUIRE(rect->CreatePart<Things::Instance>(Tags::Place(50, 10), Colors::Green)
         .As<Things::Instance>().GetColor() == Colors::Green);
      REQUIRE(rect->CreatePart<Things::Instance>(Tags::Place(10, 30), Colors::Blue)
         .As<Things::Instance>().GetColor() == Colors::Blue);
      REQUIRE(rect->CreatePart<Things::Instance>(Tags::Place(50, 30), Colors::White)
         .As<Things::Instance>().GetColor() == Colors::White);
      root.DumpHierarchy();

      WHEN("Update cycles") {
         for (int repeat = 0; repeat != 10; ++repeat) {
            // Update the scene                                         
            root.Update(16ms);

            // And interpret the scene as an image, i.e. taking a       
            // screenshot                                               
            Verbs::Interpret interpret(MetaDataOf<Things::Image*>());
            interpret.In(&root).Run();

            REQUIRE(root.GetParts().GetCount() == 4);
            REQUIRE(rect->GetParts().GetCount() == 6);
            REQUIRE(root.GetChildren().GetCount() == 1);
            REQUIRE_FALSE(root.HasParts<Things::Image>());
            REQUIRE(interpret.IsDone());
            REQUIRE(interpret->GetCount() == 1);
            REQUIRE(interpret->IsSparse());
            REQUIRE(interpret->template CastsTo<Things::Image>());

            const auto& image = interpret->As<Things::Image>();
            const auto colors = image.GetDataList<Tags::Color>();
            REQUIRE(colors);
            REQUIRE(colors->GetCount() >= 2);
            const auto& background = (*colors)[1].As<TMany<Math::RGBAf>>();
            REQUIRE(background.GetCount() == image.GetView().GetPixelCount());
            bool drawn = false;
            for (const auto& pixel : background)
               drawn |= not (pixel == Math::RGBAf {Colors::Red});
            REQUIRE(drawn);

            root.DumpHierarchy();

            // Check for memory leaks after each update cycle           
            //REQUIRE(memoryState2.Assert());
         }
      }
   }

   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
   Logger::DettachRedirector(&logFile);
}

SCENARIO("Drawing an OBJ mesh") {
   // Suppress any logging messages, so that we don't interfere with    
   // the ASCII renderer in the console. Instead, redirect all logging  
   // to an external HTML file.                                         
   Logger::ToHTML logFile {"ascii-test4.htm"};
   Logger::AttachRedirector(&logFile);
   static MemoryState memoryState;
   {
      auto root = Thing::Root<false>(
         "FTXUI", "ASCII", "FileSystem", "AssetsGeometry", "Physics"
      );
      root.CreateParts<Things::Window, Things::Renderer, Things::Layer, Things::World>();

      auto object = root.CreateChild("OBJ");
      object->CreatePart<Things::Renderable>();
      object->CreatePart<Things::Mesh>("separate-indices.obj");
      object->CreatePart<Things::Instance>(
         Tags::Size {15}, Tags::Place {20, 20, 0}, Colors::White
      );
      root.Update(16ms);

      Verbs::Interpret interpret(MetaDataOf<Things::Image*>());
      interpret.In(&root).Run();
      REQUIRE(interpret.IsDone());
      REQUIRE(interpret->GetCount() == 1);
      const auto& image = interpret->As<Things::Image>();
      const auto colors = image.GetDataList<Tags::Color>();
      REQUIRE(colors);
      REQUIRE(colors->GetCount() >= 2);
      const auto& background = (*colors)[1].As<TMany<Math::RGBAf>>();
      REQUIRE(background.GetCount() == image.GetView().GetPixelCount());
      bool drawn = false;
      for (const auto& pixel : background)
         drawn |= not (pixel == Math::RGBAf {Colors::Red});
      REQUIRE(drawn);
   }

   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
   Logger::DettachRedirector(&logFile);
}

SCENARIO("Drawing the demo castle") {
   // Suppress any logging messages, so that we don't interfere with    
   // the ASCII renderer in the console. Instead, redirect all logging  
   // to an external HTML file.                                         
   Logger::ToHTML logFile {"ascii-test5.htm"};
   Logger::AttachRedirector(&logFile);
   static MemoryState memoryState;
   {
      auto root = Thing::Root<false>(
         "FTXUI", "ASCII", "FileSystem", "AssetsGeometry", "Physics"
      );
      root.CreateParts<Things::Window, Things::Renderer, Things::Layer, Things::World>();
      auto camera = root.CreateChild("Camera");
      camera->CreatePart<Things::Camera>();
      camera->CreatePart<Things::Instance>(Tags::Place {0, 20, 20});
      auto castle = root.CreateChild("Castle");
      castle->CreatePart<Things::Renderable>();
      castle->CreatePart<Things::Instance>(Tags::Size {450}, Tags::Place {0, -5, 0});
      castle->CreatePart<Things::Mesh>("castle.obj");
      root.Update(16ms);

      Verbs::Interpret interpret(MetaDataOf<Things::Image*>());
      interpret.In(&root).Run();
      REQUIRE(interpret.IsDone());
      REQUIRE(interpret->GetCount() == 1);
      const auto& image = interpret->As<Things::Image>();
      const auto colors = image.GetDataList<Tags::Color>();
      REQUIRE(colors);
      REQUIRE(colors->GetCount() >= 2);
      const auto& background = (*colors)[1].As<TMany<Math::RGBAf>>();
      REQUIRE(background.GetCount() == image.GetView().GetPixelCount());
      bool drawn = false;
      for (const auto& pixel : background)
         drawn |= not (pixel == Math::RGBAf {Colors::Red});
      REQUIRE(drawn);

      const auto data = image.GetDataList();
      REQUIRE(data);
      const auto& glyphs = (*data)[0].As<TMany<Token>>();
      REQUIRE(glyphs.GetCount() == background.GetCount());
      size_t edges = 0;
      for (size_t i = 0; i < glyphs.GetCount(); ++i) {
         if (glyphs[i] == " ")
            continue;
         CHECK_FALSE(background[i] == Math::RGBAf {Colors::Red});
         ++edges;
      }
      REQUIRE(edges > 0);
   }

   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
   Logger::DettachRedirector(&logFile);
}

SCENARIO("Point and directional lights cast independent shadows in the same scene") {
   Logger::ToHTML logFile {"ascii-test6.htm"};
   Logger::AttachRedirector(&logFile);
   static MemoryState memoryState;
   {
      auto root = Thing::Root<false>("FTXUI", "ASCII", "FileSystem", "AssetsGeometry", "Physics");
      root.CreateParts<Things::Window, Things::Renderer, Things::Layer, Things::World>();
      root.CreatePart<Things::Camera>();

      auto geometry = root.CreateChild("Receiver and occluder");
      geometry->CreatePart<Things::Renderable>();
      geometry->CreatePart<Things::Mesh>("shadow-fixture.obj");

      const auto render = [&] {
         REQUIRE(root.Update(16ms));
         Verbs::Interpret capture(MetaDataOf<Things::Image*>());
         capture.In(&root).Run();
         REQUIRE(capture.IsDone());
         const auto pixels = capture->As<Things::Image>().GetDataList<Tags::Color>();
         REQUIRE(pixels);
         const auto& rgb = (*pixels)[1].As<TMany<Math::RGBAf>>();
         return std::vector<Math::RGBAf>(rgb.GetRaw(), rgb.GetRaw() + rgb.GetCount());
      };
      auto lamp = root.CreateChild("Warm lamp");
      auto pointPart = lamp->CreatePart<Things::Light>(Things::Light::Point, 1.75_real, Tags::Size {9_real},
         Tags::Color {Math::RGBA {255, 148, 66, 255}});
      REQUIRE(pointPart);
      auto& point = pointPart.As<Things::Light>();
      REQUIRE(point.mType == Things::Light::Point);
      lamp->CreatePart<Things::Instance>(Tags::Place {-3, 0, -2});
      const auto warm = render();

      auto fill = root.CreateChild("Fill");
      auto directionalPart = fill->CreatePart<Things::Light>(Things::Light::Directional,
         Tags::Color {Math::RGBA {0, 0, 160, 255}});
      REQUIRE(directionalPart);
      auto& directional = directionalPart.As<Things::Light>();
      auto fillInstance = fill->CreatePart<Things::Instance>();
      REQUIRE(fillInstance);
      const auto shadowed = render();
      point.mCastShadows = false;
      const auto noPointShadow = render();
      point.mCastShadows = true;
      directional.mCastShadows = false;
      const auto noDirectionalShadow = render();

      REQUIRE(warm.size() == shadowed.size());
      REQUIRE(noPointShadow.size() == shadowed.size());
      REQUIRE(noDirectionalShadow.size() == shadowed.size());
      bool mixed = false;
      float peakGreen = 0;
      float pointOcclusion = 0, directionalOcclusion = 0;
      for (size_t i = 0; i < shadowed.size(); ++i) {
         const auto& a = warm[i];
         const auto& b = shadowed[i];
         peakGreen = std::max<float>(peakGreen, a.g);
         mixed |= a.r > a.g + 0.05f and a.g > a.b + 0.05f and b.b > a.b + 0.05f;
         pointOcclusion = std::max<float>(pointOcclusion, noPointShadow[i].g - b.g);
         directionalOcclusion = std::max<float>(directionalOcclusion, noDirectionalShadow[i].b - b.b);
      }
      // Unit intensity cannot reach this channel value, even before falloff.
      CHECK(peakGreen > 0.75f);
      CHECK(mixed);
      CHECK(pointOcclusion > 0.05f);
      CHECK(directionalOcclusion > 0.05f);

      auto& fillPose = fillInstance.As<Things::Instance>();
      const auto relative = MetaTagOf<Tags::Relative>();
      auto pitch = Verbs::Move {Math::Pitchd {45}, relative}.In(&fillPose);
      REQUIRE(pitch.Run());
      auto yaw = Verbs::Move {Math::Yawd {20}, relative}.In(&fillPose);
      REQUIRE(yaw.Run());
      const auto direction = fillPose.GetViewTransform().GetColumn<2>();
      CHECK(direction[1] == doctest::Approx(0.70710678));

      const auto tiltedNoShadow = render();
      directional.mCastShadows = true;
      const auto tilted = render();
      REQUIRE(tilted.size() == shadowed.size());
      REQUIRE(tiltedNoShadow.size() == shadowed.size());
      bool shiftedShadow = false;
      for (size_t i = 0; i < tilted.size(); ++i) {
         if (noDirectionalShadow[i].b - shadowed[i].b < 0.01f
         and tiltedNoShadow[i].b - tilted[i].b > 0.2f)
            shiftedShadow = true;
      }
      CHECK(shiftedShadow);
   }

   REQUIRE(memoryState.Assert());
   REQUIRE_FALSE(Allocator::CollectGarbage());
   Logger::DettachRedirector(&logFile);
}
