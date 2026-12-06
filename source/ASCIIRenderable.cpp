///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "ASCII.hpp"
#include <Langulus/CppAPI/Physical.hpp>
#include <Langulus/Things/Hierarchy-Seek.inl>


/// Descriptor constructor                                                    
///   @param producer the renderable producer                                 
///   @param descriptor the renderable descriptor                             
ASCIIRenderable::ASCIIRenderable(ASCIILayer const* producer, Neat const& descriptor)
   : Downcastable {this}
   , ProducedFrom {producer, descriptor} {
   VERBOSE_ASCII("Initializing...");
   Couple(descriptor);
   VERBOSE_ASCII("Initialized");
}

/// First stage of destruction                                                
void ASCIIRenderable::Teardown() {
   for (auto& lod : mLOD) {
      lod.mGeometry.Reset();
      lod.mTexture.Reset();
      lod.mPipeline.Reset();
   }

   mPredefinedPipeline.Reset();
   mTextureContent.Reset();
   mGeometryContent.Reset();
   mInstances.Reset();
}

/// Get the renderer                                                          
///   @return a pointer to the renderer                                       
auto ASCIIRenderable::GetRenderer() const noexcept -> ASCIIRenderer* {
   return const_cast<ASCIIRenderer*>(GetProducer()->GetProducer());
}

/// Get VRAM geometry corresponding to an octave of this renderable           
/// This is the point where content might be generated upon request           
///   @param lod information used to extract the best LOD                     
///   @return the VRAM geometry or nullptr if content is not available        
auto ASCIIRenderable::GetGeometry(LOD const& lod) const -> ASCIIGeometry const* {
   const auto i = lod.GetAbsoluteIndex();
   if (not mLOD[i].mGeometry and mGeometryContent) {
      // Cache geometry to a more cache-friendly format                 
      const auto content = mGeometryContent->GetLOD(lod);
      Verbs::Create creator {
         Recipe::For<ASCIIGeometry>(*content)
      };
      GetRenderer()->Create(creator);
      mLOD[i].mGeometry = creator->template As<ASCIIGeometry*>();
   }

   return *mLOD[i].mGeometry;
}

/// Get VRAM texture corresponding to an octave of this renderable            
/// This is the point where content might be generated upon request           
///   @param lod information used to extract the best LOD                     
///   @return the VRAM texture or nullptr if content is not available         
auto ASCIIRenderable::GetTexture(LOD const& lod) const -> ASCIITexture const* {
   const auto i = lod.GetAbsoluteIndex();
   if (not mLOD[i].mTexture and mTextureContent) {
      // Cache texture to a more cache-friendly format                  
      const auto content = mTextureContent->GetLOD(lod);
      Verbs::Create creator {
         Recipe::For<ASCIITexture>(*content)
      };
      GetRenderer()->Create(creator);
      mLOD[i].mTexture = creator->template As<ASCIITexture*>();
   }

   return *mLOD[i].mTexture;
}

/// Get uniform color                                                         
auto ASCIIRenderable::GetColor() const -> RGBA {
   return *mColor;
}

/// Create GPU pipeline able to utilize geometry, textures and shaders        
///   @param lod information used to extract the best LOD                     
///   @param layer additional settings might be provided by the used layer    
///   @return the pipeline                                                    
auto ASCIIRenderable::GetOrCreatePipeline(
   LOD const& lod, ASCIILayer const* layer
) const -> ASCIIPipeline* {
   // Always return the predefined pipeline if available                
   if (mPredefinedPipeline)
      return *mPredefinedPipeline;

   // Always return the cached pipeline if available                    
   const auto i = lod.GetAbsoluteIndex();
   if (mLOD[i].mPipeline)
      return *mLOD[i].mPipeline;

   // Construct a pipeline                                              
   bool usingGlobalPipeline = false;
   auto recipe = Recipe::For<ASCIIPipeline>();
   auto color = SeekTag<Tags::Color>();
   if (color)
      recipe << color;
   if (layer)
      recipe << layer;

   // Get, or create the pipeline                                       
   Verbs::Create creator {Abandon(recipe)};
   GetRenderer()->Create(creator);

   creator->ForEachDeep([&](ASCIIPipeline& p) {
      if (usingGlobalPipeline)
         mPredefinedPipeline = &p;
      else
         mLOD[i].mPipeline = &p;
   });

   if (mPredefinedPipeline)
      return *mPredefinedPipeline;
   else
      return *mLOD[i].mPipeline;
}

/// Called on environment change                                              
void ASCIIRenderable::Refresh() {
   Teardown();

   // Gather all instances for this renderable, and calculate levels    
   mInstances = const_cast<ASCIIRenderable const*>(this)->GatherParts<Things::Instance, Seek::Here>();
   if (mInstances)
      mLevelRange = mInstances[0]->GetLevel();
   else
      mLevelRange = {};

   for (auto instance : mInstances)
      mLevelRange.Embrace(instance->GetLevel());

   // Attempt extracting pipeline/material/geometry/textures from owners
   const auto pipeline = SeekPart<ASCIIPipeline, Seek::Here>();
   if (pipeline) {
      mPredefinedPipeline = pipeline;
      return;
   }

   mGeometryContent = SeekPart<Things::Mesh,  Seek::Here>();
   mTextureContent  = SeekPart<Things::Image, Seek::Here>();
}
