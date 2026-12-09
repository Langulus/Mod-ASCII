///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/Code.hpp>
#include "ASCII.hpp"
#include <Langulus/Profiler.hpp>


/// Descriptor constructor                                                    
///   @param producer the pipeline producer                                   
///   @param descriptor the pipeline descriptor                               
ASCIIPipeline::ASCIIPipeline(ASCIIRenderer const* producer, Neat const& descriptor)
   : Downcastable {this}
   , ProducedFrom {producer, descriptor} {
   VERBOSE_ASCII("Initializing graphics pipeline from: ", descriptor);
   descriptor.ForEach(
      [this](const ASCIILayer& layer) {
         if (layer.GetStyle() & ASCIILayer::Hierarchical)
            mDepthTest = false;
      },
      [this](ASCIIStyle style) {
         mStyle = style;
      }
   );

   // Deside intermediate buffer size                                   
   switch (mStyle) {
   case ASCIIStyle::Halfblocks:
      mBufferScale = 2;
      break;
   case ASCIIStyle::Braille:
      mBufferScale = {2, 4};
      break;
   default:
      break;
   }
}

/// Resize the pipeline's internal buffer                                     
///   @param color uniform color value                                        
///   @param depth uniform depth value                                        
void ASCIIPipeline::Clear(RGBAf const& color, float depth) {
   mBuffer.Fill(color);
   mDepth.Fill(depth);
}

/// Resize the pipeline's internal buffer                                     
void ASCIIPipeline::Resize(int x, int y) {
   x *= mBufferScale.x;
   y *= mBufferScale.y;

   mBuffer.Resize(x, y);
   mDepth.Resize(x, y);
}

/// Draw a single renderable (used in hierarchical drawing)                   
///   @param layer the layer that we're rendering to                          
///   @param pv the projection-view matrix                                    
///   @param sub prepared renderable instance LOD to draw                     
///   @param lights list of lights to apply                                   
void ASCIIPipeline::Render(
   ASCIILayer const* layer,
   Mat4 const& pv,
   PipeSubscriber const& sub,
   const TMany<LightSubscriber>& lights
) const {
   LglsProfile();
   if (not sub.mesh)
      return;

   PipelineState ps {layer, pv, sub, lights};
   RasterizeMesh(ps);
}

void ASCIIPipeline::RenderShadow(Langulus::ASCIIRaster::ShadowMap& map,
   ASCIIGeometry const& mesh, Mat4 const& model
) {
   if (not mesh.MadeOfTriangles())
      return;
   const auto matrix = map.projection * model;
   const auto& vertices = mesh.GetVertices();
   const auto* v = vertices.GetRaw();
   for (size_t i = 0; i + 2 < vertices.GetCount(); i += 3)
      map.Draw({matrix * v[i].mPos, matrix * v[i + 1].mPos, matrix * v[i + 2].mPos});
}

template<bool LIT, bool DEPTH, bool SMOOTH, bool FOG, bool COLORIZE>
void ASCIIPipeline::RasterizeTriangle(
   PipelineState const& ps, Mat4 const& M,
   ASCIIGeometry::Vertex const* triangle,
   Langulus::ASCIIRaster::RasterVertex const& a,
   Langulus::ASCIIRaster::RasterVertex const& b,
   Langulus::ASCIIRaster::RasterVertex const& c
) const {
   LglsProfile();
   const auto transformNormal = [&](Vec3 const& normal) -> Vec3 {
      Vec3 transformed = Mat3(M) * normal;
      const auto length = transformed.Length();
      if (length > 0)
         transformed /= length;
      return transformed;
   };
   Vec3 flatNormal;
   if constexpr (LIT and not SMOOTH) {
      if (ps.mLights)
         flatNormal = transformNormal(triangle[0].mNor + triangle[1].mNor + triangle[2].mNor);
   }

   const auto& resolution = mBuffer.GetView();
   Langulus::ASCIIRaster::Rasterize(a, b, c, static_cast<int>(resolution.mWidth),
      static_cast<int>(resolution.mHeight), [&](bool front) {
         return mCull == NoCulling or (front ? mCull == CullFront : mCull == CullBack);
      }, [&](int x, int y, Real z, Real s, Real t, Real) {
         if constexpr (DEPTH) {
            auto& global_depth = ps.mLayer->mDepth.Get(x / mBufferScale.x, y / mBufferScale.y);
            if (z >= global_depth or z <= 0 or z >= 1)
               return;
            global_depth = mDepth.Get(x, y) = z;
         }

         auto& pixel = mBuffer.Get(x, y);
         Real fog = 0;
         if constexpr (FOG) {
            const Real fogNear = mFogRange.mMin.x, fogFar = mFogRange.mMax.x;
            fog = std::clamp<Real>((fogFar - (1 - z) * 1000) /
               (fogFar - fogNear), 0, 1);
            if (fog == 1) {
               pixel = mFogColor;
               return;
            }
         }

         RGBAf surface = ps.mSubscriber.color;
         if constexpr (LIT or COLORIZE) {
            Vec3 weights = a.weights * (1 - s - t) + b.weights * s + c.weights * t;
            weights /= weights.x + weights.y + weights.z;
            if constexpr (COLORIZE)
               surface *= RGBAf {triangle[0].mCol} * weights.x + RGBAf {triangle[1].mCol} * weights.y
                        + RGBAf {triangle[2].mCol} * weights.z;
            if constexpr (LIT) {
               if (ps.mLights) {
                  auto normal = flatNormal;
                  if constexpr (SMOOTH)
                     normal = transformNormal(triangle[0].mNor * weights.x
                        + triangle[1].mNor * weights.y + triangle[2].mNor * weights.z);
                  const Vec4 world = M * (triangle[0].mPos * weights.x
                     + triangle[1].mPos * weights.y + triangle[2].mPos * weights.z);
                  surface *= ps.mLayer->Illuminate(ps.mLights, world, normal);
               }
            }
         }
         if constexpr (FOG)
            surface = mFogColor * fog + surface * (1 - fog);
         pixel = surface;
      });
}

#define MAP_ARGUMENT_TO_TEMPLATE(Arg, tArgId, Nest) \
   if (Arg) { \
      constexpr bool tArg##tArgId = true;  \
      Nest \
   } \
   else { \
      constexpr bool tArg##tArgId = false; \
      Nest \
   }

/// Rasterize all primitives inside a mesh                                    
///   @param ps pipeline state                                                
void ASCIIPipeline::RasterizeMesh(PipelineState const& ps) const {
   const auto M   = ps.mSubscriber.transform;
   const auto MVP = ps.mProjectedView * M;
   auto& mesh     = ps.mSubscriber.mesh;

   if (mesh->MadeOfTriangles()) {
      // Rasterize triangles...                                         
      auto vertices = mesh->GetVertices().GetRaw();
      MAP_ARGUMENT_TO_TEMPLATE(mLit,      0,
      MAP_ARGUMENT_TO_TEMPLATE(mDepthTest,1,
      MAP_ARGUMENT_TO_TEMPLATE(mSmooth,   2,
      MAP_ARGUMENT_TO_TEMPLATE(mFog,      3,
      MAP_ARGUMENT_TO_TEMPLATE(mColorize, 4,
         for (size_t i = 0; i + 2 < mesh->GetVertices().GetCount(); i += 3) {
            Langulus::ASCIIRaster::ClipDepth({MVP * vertices[i].mPos, MVP * vertices[i + 1].mPos,
               MVP * vertices[i + 2].mPos}, [&](auto const& a, auto const& b, auto const& c) {
                  RasterizeTriangle<tArg0, tArg1, tArg2, tArg3, tArg4>(ps, M, vertices + i, a, b, c);
               });
         }
      )))));
   }
   else TODO();
}

/// Merge the pipeline's visible pixels into the layer image.
void ASCIIPipeline::Assemble(ASCIILayer const* layer, float clearDepth) const {
   LglsProfile();
   if (mBufferScale == 1) {
      for (uint32_t y = 0; y < layer->mImage.GetView().mHeight; ++y) {
         for (uint32_t x = 0; x < layer->mImage.GetView().mWidth; ++x) {
            if (mDepthTest and mDepth.Get(x, y) == clearDepth)
               continue;

            auto to = layer->mImage.GetPixel(x, y);
            auto const& from = mBuffer.Get(x, y);
            to.mSymbol = " ";
            to.mFgColor = from;
            to.mBgColor = from;
         }
      }
      if (mDepthTest)
         mDepth.Fill(clearDepth);
   }
   else TODO();
}
