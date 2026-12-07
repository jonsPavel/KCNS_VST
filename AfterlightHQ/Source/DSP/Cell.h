#pragma once
#include "Calibration.h"
#include <algorithm>
#include <cmath>
struct Cell {
 double power=0,fast=0,slow=0,keyLow=0,signalLow=0;
 double history[6]{};int head=0;
 static double target(int family,double reduction,double db){
 constexpr double level[]={-72,-60,-48,-36,-24,-18,-12,-6,-1};
 int i=0;while(i<7&&db>level[i+1])++i;
 double u=std::clamp((db-level[i])/(level[i+1]-level[i]),0.,1.);
 double v=std::clamp(reduction,0.,1.)*4;int j=std::min(3,int(v));v-=j;
 const double* g=calibration::lossDb+family*45+j*9+i;
 return std::lerp(std::lerp(g[0],g[1],u),std::lerp(g[9],g[10],u),v);
 }
 double attenuate(double key,double powerCoeff,int family,double reduction,const double* rates){
 power+=powerCoeff*(2*key*key-power);double db=10*std::log10(std::max(1e-18,power));
 double dest=target(family,reduction,db);fast+=(dest>fast?rates[0]:rates[1])*(dest-fast);slow+=(dest>slow?rates[0]:rates[2])*(dest-slow);
 return std::lerp(fast,slow,rates[3]);
 }

 // Five independently relaxing populations. Fits use relative 6 dB release
 // trajectories (20 ms pulse / 5 second hold), pooled over both mode labels.
 // These are empirical poles, not claims about individual physical components.
 double glow=0, exposure=0, depth=0, heldDose=0, previousGR=0, pools[5]{};
 double attenuate(double key,double powerCoeff,int family,double reduction,
                  const double* rates,double memory,double fs) noexcept {
  static constexpr double weights[7][2][5]={
   {{.02707,.50088,.28257,.12142,.06806},{.06686,.39245,.30144,.17336,.06589}},
   {{0,.59628,.25346,.12392,.02634},{.03136,.54416,.27613,.12190,.02645}},
   {{.28944,.16182,.34071,.16375,.04428},{.11134,.27031,.40549,.16857,.04429}},
   {{0,.09611,.39936,.14932,.35521},{.00166,.01673,.18397,.42427,.37337}},
   {{.02707,.50088,.28257,.12142,.06806},{.06686,.39245,.30144,.17336,.06589}},
   {{.11925,.27441,.24569,.27869,.08196},{.03850,.12617,.45945,.29079,.08509}},
   {{.06920,.31992,.13634,.32739,.14715},{.03295,.02144,.40754,.38825,.14982}}};
  static constexpr double inverseTime[5]={1/.062,1/.19,1/.58,1/2.95,1/17.};
  const auto& w=weights[family<14?family/2:5];
  const double dt=1./fs, mem=std::clamp(memory,0.,1.);
  const double length=.22 + mem*(.72+1.68*mem); // 0.22, 1, 2.62
  power+=powerCoeff*(2*key*key-power);
  const double dest=target(family,reduction,10*std::log10(std::max(1e-18,power)));
  const double light=std::clamp(dest/6.,0.,1.);
  exposure+=(light-exposure)*dt*(light>exposure?2.8:.72);
  heldDose=std::max(exposure,heldDose*(1.-dt*.16));
  fast+=(dest>fast?rates[0]:std::min(1.,rates[1]/length))*(dest-fast);
  slow+=(dest>slow?rates[0]:std::min(1.,rates[2]/length))*(dest-slow);
  depth=std::max(fast,depth*(1.-dt*.10));
  // Recover relative speed from the original coefficient (one-pole
  // equivalent step). No per-sample exponentials or lookups across instances.
  const double step=rates[1]*calibration::memory[family*4+1]/length;
  double tail=0;
  for(int j=0;j<5;++j){
   auto& q=pools[j];
   q+=(dest-q)*(dest>q?rates[0]:std::min(1.,inverseTime[j]*step));
   tail+=q*(w[0][j]+heldDose*(w[1][j]-w[0][j]));
  }
  // At large reductions the original two-pole measurements already agree
  // more closely. Cap the added long tail, avoiding gain reversals after a peak.
  const double legacy=fast+rates[3]*(slow-fast);
  const double confidence=std::clamp((17.-depth)/10.,0.,1.);
  const double share=confidence*std::min(1.,mem*2.);
  const double candidate=legacy+share*(tail-legacy);
  // Reweighting after a large event must never start a second attack by itself.
  const double gr=dest<=previousGR ? std::min(previousGR,candidate) : candidate;
  previousGR=gr;
  glow=std::clamp(.65*std::max(0.,gr)/12.+.35*exposure,0.,1.);
  return gr;
 }
};

