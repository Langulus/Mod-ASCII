///                                                                           
/// Langulus::Module::ASCII                                                   
/// Copyright (c) 2024 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "ASCII.hpp"
#include <Langulus/Math/Tags.hpp>
#include <Langulus/Things/Hierarchy-Gather.inl>
#include <Langulus/Things/Hierarchy-Seek.inl>


/// Descriptor constructor                                                    
///   @param producer the light producer                                      
///   @param descriptor the light descriptor                                  
ASCIILight::ASCIILight(ASCIILayer const* producer, Neat const& descriptor)
   : Downcastable {this}
   , ProducedFrom {producer, descriptor} {
   VERBOSE_ASCII("Initializing...");
   Couple(descriptor);
   descriptor.ExtractData(mType);
   descriptor.ExtractData(mCastShadows);
   SeekValueAux<Seek::Here>(descriptor, mColor);
   if (mType == Point) {
      SeekValueAux<Tags::Size, Seek::Here>(descriptor, mPointRange);
      descriptor.ExtractData(mPointIntensity);
      LglsAssert(std::isfinite(mPointRange) and mPointRange > 0, "Invalid ASCII point light range");
      LglsAssert(std::isfinite(mPointIntensity) and mPointIntensity >= 0, "Invalid ASCII point light intensity");
   }
   VERBOSE_ASCII("Initialized");
}

/// First stage of destruction                                                
void ASCIILight::Teardown() {
   mInstances.Reset();
}

/// Get light color                                                           
///   @return the color                                                       
auto ASCIILight::GetColor() const -> RGBA {
   return *mColor;
}

/// Called on environment change                                              
void ASCIILight::Refresh() {
   Teardown();

   // Gather all instances for this renderable, and calculate levels    
   mInstances = const_cast<ASCIILight const*>(this)->GatherParts<Things::Instance, Seek::Here>();
   if (mInstances)
      mLevelRange = mInstances[0]->GetLevel();
   else
      mLevelRange = {};

   for (auto instance : mInstances)
      mLevelRange.Embrace(instance->GetLevel());
}
