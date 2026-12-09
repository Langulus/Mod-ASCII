///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "../Export.hpp"
#include <Langulus/Math/Normal.hpp>
#include <Langulus/CppAPI/Mesh.hpp>


///                                                                           
///   ASCII intermediate geometry container                                   
///                                                                           
/// Optimizes a geometry art for cache friendly CPU-bound rasterization       
struct ASCIIGeometry : Things::Graphics, ProducedFrom<ASCIIRenderer> {
   using CTTI_Abstract  = No;
   using CTTI_Bases     = Things::Graphics;
   using MeshView       = Things::MeshView;

   // An interleaved cache-friendly vertex format                       
   // We can't really do that much detail with an ASCII renderer, so    
   // this general purpose vertex format should be sufficient for       
   // nearly 99% of the use cases.                                      
   struct Vertex {
      Vec4 mPos {0, 0, 0, 1};       // Vertex position                  
      Vec3 mNor {0, 0, 1};          // Vertex normal                    
      Vec2 mTex;                    // Vertex texture coordinates       
      RGBA mCol = Colors::White;    // Vertex color                     
   };

private:
   // Mesh info                                                         
   MeshView mView;
   Range3 mBounds;

   // The vertex buffer                                                 
   TMany<Vertex> mVertices;

public:
   ASCIIGeometry(ASCIIRenderer const*, Neat const&);
   void Teardown() override {
      ProducedFrom<ASCIIRenderer>::Teardown();
      Things::Graphics::Teardown();
   }

   auto MadeOfTriangles() const noexcept -> bool;
   auto GetVertices() const noexcept -> TMany<Vertex> const&;
   auto GetBounds() const noexcept -> Range3 const& { return mBounds; }
};
