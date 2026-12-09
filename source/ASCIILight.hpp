///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#pragma once
#include "Export.hpp"
#include <Langulus/CppAPI/Physical.hpp>


///                                                                           
///   Light source part                                                       
struct ASCIILight final : Things::Light, ProducedFrom<ASCIILayer> {
   using CTTI_Abstract  = No;
   using CTTI_Producer  = ASCIILayer;
   using CTTI_Bases     = Things::Light;

protected:
   friend struct ASCIILayer;

   // Precompiled instances and levels, updated on Refresh()            
   Pin<RGBA, Tags::Color> mColor = Colors::White;
   TMany<Things::Instance const*> mInstances;
   LevelRange mLevelRange;
   Real mPointRange = 8;
   Real mPointIntensity = 1;

public:
   ASCIILight(ASCIILayer const*, Neat const&);

   auto GetColor() const -> RGBA;

   void Refresh();
   void Teardown();
};
