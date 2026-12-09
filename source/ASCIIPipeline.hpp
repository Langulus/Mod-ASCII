///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "Export.hpp"
#include "inner/ASCIITexture.hpp"
#include "inner/ASCIIGeometry.hpp"
#include "inner/ASCIIShadows.hpp"
#include <Langulus/Math/Normal.hpp>
#include <Langulus/CppAPI/Mesh.hpp>
#include <Langulus/CppAPI/IO.hpp>


/// Compiled renderable                                                       
struct PipeSubscriber {
   // Overall color                                                     
   RGBAf color;
   // Instance transformation                                           
   Mat4 transform;
   // Mesh                                                              
   ASCIIGeometry const* mesh;
   // Texture                                                           
   ASCIITexture const*  texture;
};

/// Convert to text, by writing a short name and address                      
LANGULUS_MORPHISM_CUSTOM(PipeSubscriber, {
   return Annies::Text::Mention(from);
}, Annies::Text);

/// A compiled light                                                          
struct LightSubscriber {
   // Light color premultiplied by intensity                            
   RGBAf color;
   // Light position in world space, used for calculating point lights  
   Vec3 position;
   // World-space direction toward the light, opposite the incoming rays
   Vec3 direction;
   // Type of the light                                                 
   Things::Light::Type type;
   Real range;
   bool castsShadows;
   static constexpr size_t NoShadow = static_cast<size_t>(-1);
   size_t firstShadow = NoShadow;
};

/// Convert to text, by writing a short name and address                      
LANGULUS_MORPHISM_CUSTOM(LightSubscriber, {
   return Annies::Text::Mention(from);
}, Annies::Text);


/// Defines how pixels are mapped onto symbols                                
enum class ASCIIStyle {
   Text = 0,      // Just for drawing text as it is                     

   Fullblocks,    // ' ', '░', '▒', '▓', '█'                            

   Halfblocks,    // ▖,	▗,	▘,	▙,	▚,	▛,	▜,	▝,	▞,	▟,                      

   Braille        //  , ⠁, ⠂, ⠃, ⠄, ⠅, ⠆, ⠇, ⠈, ⠉, ⠊, ⠋, ⠌, ⠍, ⠎, ⠏,    
                  // ⠐, ⠑, ⠒, ⠓, ⠔, ⠕, ⠖, ⠗, ⠘, ⠙, ⠚, ⠛, ⠜, ⠝, ⠞, ⠟,    
                  // ⠠, ⠡, ⠢, ⠣, ⠤, ⠥, ⠦, ⠧, ⠨, ⠩, ⠪, ⠫, ⠬, ⠭, ⠮, ⠯,    
                  // ⠰, ⠱, ⠲, ⠳, ⠴, ⠵, ⠶, ⠷, ⠸, ⠹, ⠺, ⠻, ⠼, ⠽, ⠾, ⠿     
                  // ⡀, ⡁, ⡂, ⡃, ⡄, ⡅, ⡆, ⡇, ⡈, ⡉, ⡊, ⡋, ⡌, ⡍, ⡎, ⡏     
                  // ⡐, ⡑, ⡒, ⡓, ⡔, ⡕, ⡖, ⡗, ⡘, ⡙, ⡚, ⡛, ⡜, ⡝, ⡞, ⡟,    
                  // ⡠, ⡡, ⡢, ⡣, ⡤, ⡥, ⡦, ⡧, ⡨, ⡩, ⡪, ⡫, ⡬, ⡭, ⡮, ⡯,    
                  // ⡰, ⡱, ⡲, ⡳, ⡴, ⡵, ⡶, ⡷, ⡸, ⡹, ⡺, ⡻, ⡼, ⡽, ⡾, ⡿,    
                  // ⢀, ⢁, ⢂, ⢃, ⢄, ⢅, ⢆, ⢇, ⢈, ⢉, ⢊, ⢋, ⢌, ⢍, ⢎, ⢏,    
                  // ⢐, ⢑, ⢒, ⢓, ⢔, ⢕, ⢖, ⢗, ⢘, ⢙, ⢚, ⢛, ⢜, ⢝, ⢞, ⢟,    
                  // ⢠, ⢡, ⢢, ⢣, ⢤, ⢥, ⢦, ⢧, ⢨, ⢩, ⢪, ⢫, ⢬, ⢭, ⢮, ⢯,    
                  // ⢰, ⢱, ⢲, ⢳, ⢴, ⢵, ⢶, ⢷, ⢸, ⢹, ⢺, ⢻, ⢼, ⢽, ⢾, ⢿,    
                  // ⣀, ⣁, ⣂, ⣃, ⣄, ⣅, ⣆, ⣇, ⣈, ⣉, ⣊, ⣋, ⣌, ⣍, ⣎, ⣏,    
                  // ⣐, ⣑, ⣒, ⣓, ⣔, ⣕, ⣖, ⣗, ⣘, ⣙, ⣚, ⣛, ⣜, ⣝, ⣞, ⣟,    
                  // ⣠, ⣡, ⣢, ⣣, ⣤, ⣥, ⣦, ⣧, ⣨, ⣩, ⣪, ⣫, ⣬, ⣭, ⣮, ⣯,    
                  // ⣰, ⣱, ⣲, ⣳, ⣴, ⣵, ⣶, ⣷, ⣸, ⣹, ⣺, ⣻, ⣼, ⣽, ⣾, ⣿     
};


///                                                                           
///   ASCII pipeline                                                          
///                                                                           
/// Rasterizes vector graphics into the backbuffer of an ASCIILayer           
struct ASCIIPipeline : Things::Graphics, ProducedFrom<ASCIIRenderer> {
   using CTTI_Abstract  = No;
   using CTTI_Bases     = Things::Graphics;

private:
   // Toggle depth testing and writing                                  
   bool mDepthTest = true;
   // Toggle light calculation                                          
   bool mLit = true;
   // Toggle smooth shading                                             
   bool mSmooth = false;
   // Toggle fog calculation                                            
   bool mFog = true;
   RGBAf mFogColor = {0.30f, 0, 0, 1.0f};
   Range1 mFogRange = {5, 25};
   // Toggle vertex colors                                              
   bool mColorize = false;

   // Toggle culling                                                    
   enum Cull {
      NoCulling, CullBack, CullFront
   } mCull = CullFront;
   
   // Rendering style                                                   
   ASCIIStyle mStyle = ASCIIStyle::Fullblocks;

   // Some styles involve more pixels per character                     
   // Halfblocks are 2x2 pixels per symbol, while Braille is 2x4        
   Scale2i mBufferScale;

   // An intermediate render buffer, used only by the pipeline          
   // This buffer is then compiled into an image inside ASCIILayer      
   mutable ASCIIBuffer<RGBAf> mBuffer;

   // Intermediate (may be sub-pixel) depth buffer, that also acts as   
   // a stencil buffer (pixel is valid if depth is not at max)          
   mutable ASCIIBuffer<float> mDepth;
   
public:
   ASCIIPipeline(ASCIIRenderer const*, Neat const&);

   void Clear(RGBAf const&, float);
   void Resize(int x, int y);
   void Render(ASCIILayer const*, Mat4 const&, PipeSubscriber const&, const TMany<LightSubscriber>&) const;
   static void RenderShadow(Langulus::ASCIIRaster::ShadowMap&, ASCIIGeometry const&, Mat4 const&);
   void Assemble(ASCIILayer const*, float clearDepth) const;

private:
   struct PipelineState {
      ASCIILayer const* mLayer;
      Mat4 const& mProjectedView;
      PipeSubscriber const& mSubscriber;
      const TMany<LightSubscriber>& mLights;
   };

   void RasterizeMesh(PipelineState const&) const;

   template<bool LIT, bool DEPTH, bool SMOOTH, bool FOG, bool COLORIZE>
   void RasterizeTriangle(
      PipelineState const&,
      Mat4 const&,
      ASCIIGeometry::Vertex const*,
      Langulus::ASCIIRaster::RasterVertex const&,
      Langulus::ASCIIRaster::RasterVertex const&,
      Langulus::ASCIIRaster::RasterVertex const&
   ) const;
};
