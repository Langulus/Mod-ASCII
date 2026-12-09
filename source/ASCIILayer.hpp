///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "ASCIICamera.hpp"
#include "ASCIIRenderable.hpp"
#include "ASCIILight.hpp"
#include <Langulus/TSet.hpp>
#include <Langulus/Factory.hpp>


struct RenderConfig {
   RGBAf mClearColor;
   float mClearDepth;
};

/// Each cached level contains something renderable. Each level contains      
/// a set of relevant pipelines, and each of these pipelines draws a list of  
/// precompiled renderables and a list of precompiled lights.
struct CachedLevelBatched {
   TMany<LightSubscriber> mLights;
   TMapUnsorted<const ASCIIPipeline*, TMany<PipeSubscriber>> mPipelines;
};

/// Each cached level contains something renderable. Each level contains      
/// a a list if pipe-renderable pairs that have to be drawn in the order they 
/// appear and a list of precompiled lights.
struct CachedLevelHierarchical {
   TMany<LightSubscriber> mLights;
   TMany<TPair<const ASCIIPipeline*, PipeSubscriber>> mPipelines;
};

/// For each enabled camera, there exist N cached levels optimized for batch  
/// rendering                                                                 
using BatchSequence = TMapUnsorted<const ASCIICamera*, TMapSorted<Level, CachedLevelBatched>>;

/// For each enabled camera, there exist N cached levels sorted in a          
/// descending hierarchical order                                             
using HierarchicalSequence = TMapUnsorted<const ASCIICamera*, TMapSorted<Level, CachedLevelHierarchical>>;


///                                                                           
///   Graphics layer part                                                     
///                                                                           
///   A logical group of cameras, renderables, and lights, isolated from      
/// other layers. Useful for capsulating a GUI, for example. Layers can blend 
/// with each other, but never interact in any other way.                     
struct ASCIILayer : Things::Layer, ProducedFrom<ASCIIRenderer> {
   using CTTI_Abstract  = No;
   using CTTI_Producer  = ASCIIRenderer;
   using CTTI_Bases     = Things::Layer;
   using CTTI_Ability   = Verbs::Create;

protected:
   friend struct ASCIICamera;
   friend struct ASCIIRenderable;
   friend struct ASCIILight;
   friend struct ASCIIPipeline;
   friend struct ASCIIRenderer;

   // List of cameras                                                   
   TFactory<ASCIICamera> mCameras;
   // Fallback camera, for when no custom ones exist                    
   ASCIICamera mFallbackCamera;

   // List of rendererables                                             
   TFactory<ASCIIRenderable> mRenderables;
   // List of lights                                                    
   TFactory<ASCIILight> mLights;

   // The compiled batch render sequence                                
   BatchSequence mBatchSequence;
   // The compiled hierarchical render sequence                         
   HierarchicalSequence mHierarchicalSequence;

   // Depth buffer                                                      
   mutable ASCIIBuffer<float> mDepth;
   std::vector<Langulus::ASCIIRaster::ShadowMap> mShadowmaps;

   // The final, combined rendered layer image, after all pipelines,    
   // texturization and illumination. All layer's images are later      
   // blended together into the final ASCIIRenderer's backbuffer        
   mutable ASCIIImage mImage;


   /// The layer style determines how the scene will be compiled              
   /// Combine these flags to configure the layer to your needs               
   enum Style {
      // Batched layers are compiled for optimal performance, by        
      // grouping all similar renderables and drawing them at once.     
      // This is the opposite of hierarchical rendering, because it     
      // destroys the order in which renderables appear. It is best     
      // suited for non-blended, depth-tested scenes.                   
      Batched = 0,

      // Hierarchical layers preserve the order in which elements occur 
      // It is the opposite of batched rendering, because structure is  
      // preserved. This style is a bit less efficient, but is mandatory
      // for rendering UI, for example                                  
      Hierarchical = 1,

      // A multilevel layer supports instances that are not in the      
      // default human level. It is useful for rendering objects of the 
      // size of the universe, or of the size of atoms, depending on    
      // the camera configuration. Works by rendering the biggest       
      // levels first, working down to the camera's level range,        
      // clearing the depth after each successive level. This way one   
      // can seamlessly compose infinitely complex scenes. Needless to  
      // say, this incurs some performance penalty, despite being as    
      // optimized as possible.                                         
      Multilevel = 2,

      // If enabled will sort instances by distance to camera (depth),  
      // before committing them for rendering                           
      Sorted = 4,

      // The default visual layer style                                 
      Default = Batched | Multilevel
   };

   Style mStyle = Style::Default;

public:
   ASCIILayer(ASCIIRenderer const*, Neat const&);

   void Create(Verb&);
   void Generate();
   void Render(RenderConfig const&);
   void Teardown();

   auto GetStyle()  const noexcept -> Style;
   auto GetWindow() const noexcept -> Things::Window const*;

private:
   void CompileCameras();

   void CompileLevels();
   void CompileLevelBatched(ASCIICamera const&, Level);
   void CompileLevelHierarchical(ASCIICamera const&, Level);

   void CompileThing(Thing const*, LOD&, ASCIICamera const&);
   void CompileInstance(ASCIIRenderable const*, Things::Instance const*, LOD&, ASCIICamera const&);
   void CompileLight(ASCIILight const*, Things::Instance const*, LOD&, ASCIICamera const&);

   void BuildShadowmaps(ASCIICamera const&, Level, TMany<LightSubscriber>&);
   auto Illuminate(TMany<LightSubscriber> const&, Vec4 const&, Vec3 const&) const -> RGBAf;
   void RenderBatched(RenderConfig const&);
   void RenderHierarchical(RenderConfig const&);
   void AddEdgeGlyphs(float clearDepth, ASCIICamera const&) const;
};
