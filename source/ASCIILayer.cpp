///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "ASCII.hpp"
#include "inner/ASCIIEdges.hpp"
#include <Langulus/CppAPI/Platform.hpp>
#include <Langulus/CppAPI/Physical.hpp>
#include <Langulus/Profiler.hpp>
#include <Langulus/Things/Hierarchy-Gather.inl>


/// Descriptor constructor                                                    
///   @param producer the camera producer                                     
///   @param descriptor the camera descriptor                                 
ASCIILayer::ASCIILayer(ASCIIRenderer const* producer, Neat const& descriptor)
   : Downcastable    {this}
   , ProducedFrom    {producer, descriptor}
   , mFallbackCamera {this}
   , mImage          {producer} {
   VERBOSE_ASCII("Initializing...");
   Couple(descriptor);
   VERBOSE_ASCII("Initialized");
}

/// First stage destruction                                                   
void ASCIILayer::Teardown() {
   mImage.Reset();
   mDepth.Reset();
   mHierarchicalSequence.Reset();
   mBatchSequence.Reset();
   mLights.Teardown();
   mRenderables.Teardown();
   mFallbackCamera.Teardown();
   mCameras.Teardown();
}

/// Create/destroy renderables, cameras, lights                               
///   @param verb creation verb                                               
void ASCIILayer::Create(Verb& verb) {
   mCameras.Create(this, verb);
   mRenderables.Create(this, verb);
   mLights.Create(this, verb);
}

/// Generate the draw list for the layer                                      
///   @param pipelines [out] a set of all used pipelines                      
///   @return true if anything renderable was generated                       
void ASCIILayer::Generate() {
   mBatchSequence.Clear();
   mHierarchicalSequence.Clear();

   CompileCameras();
   CompileLevels();
}

/// Compile the camera transformations                                        
void ASCIILayer::CompileCameras() {
   for (auto& camera : mCameras)
      camera.Compile();
}

/// Compile all levels and their instances                                    
///   @return the number of relevant cameras                                  
void ASCIILayer::CompileLevels() {
   if (not mCameras) {
      mFallbackCamera.mPerspective = false;
      mFallbackCamera.Compile();

      // No camera, so just render default level on the whole screen    
      if (mStyle & Style::Hierarchical)
         CompileLevelHierarchical(mFallbackCamera, Level::Default);
      else
         CompileLevelBatched(mFallbackCamera, Level::Default);
   }
   else for (auto const& cam : mCameras) {
      if (mStyle & Style::Multilevel) {
         // Multilevel style - tests all camera-visible levels          
         for (auto level  = cam.mObservableRange.mMax;
                   level >= cam.mObservableRange.mMin; --level) {
            if (mStyle & Style::Hierarchical)
               CompileLevelHierarchical(cam, level);
            else
               CompileLevelBatched(cam, level);
         }
      }
      else if (cam.mObservableRange.Contains(Level::Default)) {
         // Default level style - checks only if camera sees default    
         if (mStyle & Style::Hierarchical)
            CompileLevelHierarchical(cam, Level::Default);
         else
            CompileLevelBatched(cam, Level::Default);
      }
   }
}

/// Compile a single level's instances hierarchical style                     
///   @param cam the camera to compile                                        
///   @param level the level to compile                                       
void ASCIILayer::CompileLevelHierarchical(ASCIICamera const& cam, Level level) {
   // Construct view and frustum for culling                            
   LOD lod {level, cam.GetViewTransform(level), cam.mProjection};

   // Nest-iterate all children of the layer owner                      
   for (auto const& owner : GetOwners())
      CompileThing(owner, lod, cam);
}

/// Compile a single level's instances batched style                          
///   @param cam the camera to compile                                        
///   @param level the level to compile                                       
void ASCIILayer::CompileLevelBatched(ASCIICamera const& cam, Level level) {
   // Construct view and frustum for culling                            
   LOD lod {level, cam.GetViewTransform(level), cam.mProjection};

   // Iterate all renderables                                           
   for (auto const& renderable : mRenderables) {
      if (not renderable.mInstances)
         CompileInstance(&renderable, nullptr, lod, cam);
      else for (auto instance : renderable.mInstances)
         CompileInstance(&renderable, instance, lod, cam);
   }

   // Iterate all lights. Lights will be added only if there are        
   // renderables for the given camera                                  
   for (auto const& light : mLights) {
      if (not light.mInstances)
         CompileLight(&light, nullptr, lod, cam);
      else for (auto instance : light.mInstances)
         CompileLight(&light, instance, lod, cam);
   }
}

/// Compile an entity and all of its children entities                        
/// Used only for hierarchical styled layers                                  
///   @param thing entity to compile                                          
///   @param lod the lod state to use                                         
///   @param cam the camera to compile                                        
void ASCIILayer::CompileThing(Thing const* thing, LOD& lod, ASCIICamera const& cam) {
   // Iterate all renderables of the entity, which are part of this     
   // layer - disregard all others layers                               
   const auto renderables = thing->GatherParts<ASCIIRenderable, Seek::Here>();
   for (auto renderable : renderables) {
      if (not mRenderables.Owns(renderable))
         continue;

      if (not renderable->mInstances)
         CompileInstance(renderable, nullptr, lod, cam);
      else for (auto instance : renderable->mInstances)
         CompileInstance(renderable, instance, lod, cam);
   }

   // Iterate all lights of the entity, which are part of this          
   // layer - disregard all others layers. Lights will be added only    
   // if there are renderables for the given camera                     
   const auto lights = thing->GatherParts<ASCIILight, Seek::Here>();
   for (auto light : lights) {
      if (not mLights.Owns(light))
         continue;

      if (not light->mInstances)
         CompileLight(light, nullptr, lod, cam);
      else for (auto instance : light->mInstances)
         CompileLight(light, instance, lod, cam);
   }

   // Nest to children                                                  
   for (auto child : thing->GetChildren())
      CompileThing(child, lod, cam);
}

/// Compile a single renderable instance, culling it if able                  
/// This will create or reuse a pipeline, capable of rendering it             
///   @param renderable the renderable to compile                             
///   @param instance the instance to compile                                 
///   @param lod the lod state to use                                         
///   @param cam the camera to compile                                        
void ASCIILayer::CompileInstance(
   ASCIIRenderable const* renderable,
   Things::Instance const* instance,
   LOD& lod, ASCIICamera const& cam
) {
   if (not instance) {
      // No instances, so culling based only on default level           
      if (lod.mLevel != Level::Default)
         return;
      lod.Transform();
   }
   else {
      // Instance available, so do frustum culling                      
      if (instance->Cull(lod))
         return;
      lod.Transform(instance->GetModelTransform(lod));
   }

   // Get relevant pipeline and geometry                                
   const auto* pipeline = renderable->GetOrCreatePipeline(lod, this);
   if (not pipeline)
      return;

   auto* geometry = renderable->GetGeometry(lod);
   if (not geometry)
      return;

   // Cache the instance in the appropriate sequence                    
   if (mStyle & Style::Hierarchical) {
      auto cachedCam = mHierarchicalSequence.Find(&cam);
      if (not cachedCam) {
         mHierarchicalSequence.Merge(&cam);
         cachedCam = mHierarchicalSequence.Find(&cam);
      }

      auto cachedLvl = cachedCam.GetVal().Find(-lod.mLevel);
      if (not cachedLvl) {
         cachedCam.GetVal().Merge(-lod.mLevel);
         cachedLvl = cachedCam.GetVal().Find(-lod.mLevel);
      }

      auto& cachedPipes = cachedLvl.GetVal().mPipelines;
      cachedPipes << TPair { pipeline, PipeSubscriber {
         instance
            ? renderable->GetColor() * instance->GetColor()
            : renderable->GetColor(),
         lod.mModel, 
         renderable->GetGeometry(lod),
         renderable->GetTexture(lod)
      }};
   }
   else {
      auto cachedCam = mBatchSequence.Find(&cam);
      if (not cachedCam) {
         mBatchSequence.Merge(&cam);
         cachedCam = mBatchSequence.Find(&cam);
      }

      auto cachedLvl = cachedCam.GetVal().Find(-lod.mLevel);
      if (not cachedLvl) {
         cachedCam.GetVal().Merge(-lod.mLevel);
         cachedLvl = cachedCam.GetVal().Find(-lod.mLevel);
      }

      auto cachedPipe = cachedLvl.GetVal().mPipelines.Find(pipeline);
      if (not cachedPipe) {
         cachedLvl.GetVal().mPipelines.Merge(pipeline);
         cachedPipe = cachedLvl.GetVal().mPipelines.Find(pipeline);
      }

      auto& cachedRends = cachedPipe.GetVal();
      cachedRends << PipeSubscriber {
         instance
            ? renderable->GetColor() * instance->GetColor()
            : renderable->GetColor(),
         lod.mModel,
         renderable->GetGeometry(lod),
         renderable->GetTexture(lod)
      };
   }
}

/// Compile a single light instance                                           
///   @attention lights aren't added to scenes that do not have renderables,  
///      and compiling them relies on the precompiled renderables to hint at  
///      what depth range is relevant in the scene, so that the shadowmaps    
///      are packed as tightly as possible                                    
///   @param light the light to compile                                       
///   @param instance the instance to compile                                 
///   @param lod the lod state to use                                         
///   @param cam the camera to compile                                        
void ASCIILayer::CompileLight(
   ASCIILight const* light,
   Things::Instance const* instance,
   LOD& lod, ASCIICamera const& cam
) {
   if (not instance) {
      // No instances, so culling based only on default level           
      if (lod.mLevel != Level::Default)
         return;
      lod.Transform();
   }
   else {
      // Instance available, so do frustum culling                      
      //TODO lights need a bit more complicated culling
      //if (instance->Cull(lod))
      //   return;
      lod.Transform(instance->GetModelTransform(lod));
   }

   auto push_in = [&](auto& sequence) {
      auto cachedCam = sequence.Find(&cam);
      if (not cachedCam)
         return;

      auto cachedLvl = cachedCam.GetVal().Find(-lod.mLevel);
      if (not cachedLvl)
         return;

      const Mat4 MV = instance
         ? instance->GetViewTransform(cachedLvl.GetKey())
         : Mat4 {};

      cachedLvl.GetVal().mLights << LightSubscriber {
         instance ? light->GetColor() * instance->GetColor()
                  : light->GetColor(),
         instance ? light->GetProjection(cachedLvl.GetVal().mDepthRange) * MV.Invert()
                  : light->GetProjection(cachedLvl.GetVal().mDepthRange),
         MV.GetPosition(),
         MV.GetView().Normalize(),
         light->mType
      };
   };

   // Cache the instance in the appropriate sequence                    
   if (mStyle & Style::Hierarchical)
      push_in(mHierarchicalSequence);
   else
      push_in(mBatchSequence);
}

/// Render the layer to a specific command buffer and framebuffer             
///   @param config where to render to                                        
void ASCIILayer::Render(RenderConfig const& config) const {
   LglsProfile();
   const int sizex = static_cast<int>(GetWindow()->GetSize().x);
   const int sizey = static_cast<int>(GetWindow()->GetSize().y);

   mImage.Resize(sizex, sizey);
   mDepth.Resize(sizex, sizey);

   mImage.Fill(" ", Colors::White, Colors::Red);
   mDepth.Fill(config.mClearDepth);

   if (mStyle & Style::Hierarchical)
      RenderHierarchical(config);
   else
      RenderBatched(config);
}

/// Render all instanced renderables in the order with least overhead         
/// This is used only for Batched style layers                                
///   @param cfg render configuration                                         
void ASCIILayer::RenderBatched(RenderConfig const& cfg) const {
   // Rendering from each custom camera's point of view                 
   for (const auto& camera : mBatchSequence) {
      // Draw all relevant levels from the camera's POV                 
      for (const auto& level : camera.GetVal()) {
         const auto projectedView = camera.GetKey()->mProjection
            * camera.GetKey()->GetViewTransform(level.GetKey()).Invert();

         // Involve all relevant pipelines for that level               
         for (const auto& pipeline : level.GetVal().mPipelines) {
            // Draw all renderables that use that pipeline in their     
            // current LOD state, from that particular level & POV      
            for (auto const& instance : pipeline.GetVal())
               pipeline.GetKey()->Render(this, projectedView, instance, level.GetVal().mLights);

            // Assemble after everything has been drawn                 
            pipeline.GetKey()->Assemble(this, cfg.mClearDepth);
         }

         AddEdgeGlyphs(cfg.mClearDepth, *camera.GetKey());
         // Clear global depth after rendering each level               
         mDepth.Fill(cfg.mClearDepth);
      }
   }
}

/// Render all instanced renderables in the order they appear in the scene    
/// This is used only for Hierarchical style layers                           
///   @param cfg render configuration                                         
void ASCIILayer::RenderHierarchical(RenderConfig const& cfg) const {
   // Rendering from each custom camera's point of view                 
   for (const auto& camera : mHierarchicalSequence) {
      // Draw all relevant levels from the camera's POV                 
      for (const auto& level : camera.GetVal()) {
         const auto projectedView = camera.GetKey()->mProjection
            * camera.GetKey()->GetViewTransform(level.GetKey()).Invert();

         // Render all relevant pipe-renderable pairs for that level    
         for (auto const& instance : level.GetVal().mPipelines) {
            instance.GetKey()->Render(this, projectedView, instance.GetVal(), level.GetVal().mLights);

            // Assemble after each draw in order to keep hierarchy      
            instance.GetKey()->Assemble(this, cfg.mClearDepth);
         }

         // Clear depth after rendering each level                      
         mDepth.Fill(cfg.mClearDepth);
      }
   }
}

void ASCIILayer::AddEdgeGlyphs(float clearDepth, ASCIICamera const& camera) const {
   const auto width = static_cast<int>(mImage.GetView().mWidth);
   const auto height = static_cast<int>(mImage.GetView().mHeight);
   for (int y = 1; y + 1 < height; ++y) {
      for (int x = 1; x + 1 < width; ++x) {
         const auto center = mDepth.Get(x, y);
         if (center == clearDepth)
            continue;

         const auto glyph = Langulus::ASCII::EdgeGlyph({
            mDepth.Get(x-1, y-1), mDepth.Get(x, y-1), mDepth.Get(x+1, y-1),
            mDepth.Get(x-1, y  ), center,             mDepth.Get(x+1, y  ),
            mDepth.Get(x-1, y+1), mDepth.Get(x, y+1), mDepth.Get(x+1, y+1)
         }, clearDepth, [&](int index) -> RGBAf const& {
            return mImage.GetPixel(x + index % 3 - 1, y + index / 3 - 1).mBgColor;
         }, [&](int dx, int dy) -> std::optional<float> {
            const auto sx = x + dx, sy = y + dy;
            if (sx < 0 or sx >= width or sy < 0 or sy >= height)
               return {};
            return mDepth.Get(sx, sy);
         });
         if (glyph == " ")
            continue;

         auto pixel = mImage.GetPixel(x, y);
         pixel.mSymbol = glyph;
         Real distance = 0;
         if (camera.mPerspective) {
            const auto view = camera.mProjectionInverted * Vec4 {0, 0, center, 1};
            distance = Math::Abs(view.z / view.w);
         }
         pixel.mFgColor = Langulus::ASCII::EdgeForeground(pixel.mBgColor, distance);
      }
   }
}

/// Get the style of a layer                                                  
///   @return the layer style                                                 
auto ASCIILayer::GetStyle() const noexcept -> Style {
   return mStyle;
}

/// Get the window of a layer                                                 
///   @return the window interface                                            
auto ASCIILayer::GetWindow() const noexcept -> Things::Window const* {
   return mProducer->GetWindow();
}
