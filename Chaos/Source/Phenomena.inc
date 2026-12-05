// Seeded two-source network. All state is local to a voice. No heap or locks.
struct Particle {
    int type=0;
    float base=0,ratio=0,slope=0,rate=0,phase=0,sub=0,clock=1,step=0;
    float lo=0,lp=0,prev=0,held=0,burst=0,pan=0,scatter=0,decay=0;
    Random random{};
};
struct Phenomenon {
    Particle part[2];
    float mix=0,link=0,cycle=0,drift=0,fade=0,sign=0;
    int contour=0;
};
void configure(Phenomenon& f,uint32_t seed,float rate) const noexcept {
    auto r=rng(seed^0xa873de15u);
    int type=int(r.next()%12);
    for(int i=0;i<2;++i){
        auto& a=f.part[i];a.type=i?(type+1+r.next()%11)%12:type;
        a.random=rng(r.next());a.base=std::exp2(r.range(-2.5f,2.5f));
        a.ratio=r.range(.24f,9.9f);a.slope=r.sym()*r.range(.3f,3.1f);
        a.rate=std::exp2(r.range(1.f,5.7f));a.pan=r.sym();
        a.scatter=r.range(.12f,.92f);a.decay=r.range(1.8f,11.f);
    }
    f.mix=r.range(.075f,.43f);f.link=r.range(-.68f,.68f);
    f.drift=r.range(.16f,3.9f)/rate;f.contour=int(r.next()%5);f.sign=r.sym();
}
float particle(Particle& a,float pitch,float t,float lfo,float tone,float motion,float mod)const noexcept{
    const float white=a.random.sym();
    const float freq=clip(pitch*a.base*(.45f+tone*1.3f),24.f*invRate,.22f);
    const float colour=clip((.015f+tone*tone*.64f)*(48000.f*invRate)*(1+.52f*lfo+.3f*mod),.003f,.94f);
    a.lo+=colour*(white-a.lo);a.lp+=colour*(a.lo-a.lp);
    const float wind=(a.lo-a.lp)*(2.6f-1.5f*colour);
    const float speed=a.rate*(.16f+motion*2.15f);
    if(a.clock>=1){
        a.clock-=1;a.held=a.random.sym();a.burst=1;
        a.step=speed*invRate*(1+a.scatter*a.random.sym());
    }
    a.clock+=a.step;
    a.burst*=std::max(0.f,1-a.step*a.decay);
    const float gate=a.burst*(1.f-.9f*a.burst)*3.4f;
    const float sweep=a.slope>=0?t:1-t;
    float d=freq*(1+.4f*lfo+.24f*mod);
    switch(a.type){
      case 0:d*=.38f+4*a.burst*a.burst;break;
      case 1:case 6:d*=.17f+std::abs(a.slope)*3*sweep*sweep;break;
      case 2:case 7:case 10:d*=1+.78f*a.held;break;
      case 4:d*=.3f+a.burst*(2.5f+a.held);break;
      case 9:d*=.25f+2.3f*std::abs(lfo);break;
      default:break;
    }
    d=clip(d,15*invRate,.39f);
    const float p=advance(a.phase,d),q=advance(a.sub,std::min(.44f,d*a.ratio));
    const float x=sin1(p),y=sin1(q),ring=x*y;
    float z=0;
    switch(a.type){
      case 0:z=(.64f*x+.6f*white*a.burst)*(.09f+gate);break; // tumbling impacts
      case 1:z=wind*1.65f+(.12f+.48f*sweep)*sin1(p+wind*.28f);break; // fly-by
      case 2:z=gate*(.72f*sin1(p+.31f*y)+.38f*wind);break; // droplets
      case 3:z=(.65f*x+.43f*y+.47f*ring)*(.24f+gate);break; // metal
      case 4:z=(white-a.lo)*(.07f+gate)+.28f*x*gate;break; // debris
      case 5:z=wind*(1.2f+.8f*lfo)+.32f*a.lp+.26f*wind*y;break; // air
      case 6:z=.78f*sin1(p+y*(.03f+.65f*tone*sweep)+.12f*mod);break; // laser
      case 7:z=.58f*a.held+.45f*(2*p-1-blep(p,d))*gate+.17f*white;break; // broken clock
      case 8:z=.72f*sin1(p+.21f*y+.17f*a.prev)+.34f*ring;break; // feedback
      case 9:z=.74f*x*(.6f+.4f*y)+.82f*wind*gate;break; // motor
      case 10:z=(.62f*ring+.53f*y)*(.1f+gate)+.55f*wind;break; // insects
      default:z=.71f*sin1(p+(.18f+.14f*lfo)*y)+.26f*sin1(p*2)+.17f*wind;break;
    }
    return a.prev=soft(z);
}
float phenomenon(Phenomenon& f,float pitch,float u,bool shot,const Controls& c,float& side,float& env)const noexcept{
    float wave=sin1(advance(f.cycle,f.drift*(.3f+c.motion*2.4f)));
    float t=shot?u:.5f+.5f*wave;
    float lfo=wave*c.motion;
    float a=particle(f.part[0],pitch,t,lfo,c.tone,c.motion,f.link*f.part[1].prev);
    float b=particle(f.part[1],pitch,t,-lfo,c.tone,c.motion,f.link*a);
    float k=clip(f.mix+.15f*lfo,.04f,.55f);
    side=.45f*(a*f.part[0].pan-b*f.part[1].pan)+.28f*lfo*(a+b);
    if(shot){
        float tail=1-u;
        switch(f.contour){
          case 0:env*=tail/(1+9*u);break;
          case 1:env*=(.04f+.96f*u*u)*std::min(1.f,tail*21);break;
          case 2:env*=4*u*tail;break;
          case 3:env*=std::min(1.f,tail*12)*(.56f+.44f*wave);break;
          default:env*=tail;break;
        }
    }
    return 1.42f*soft(a*(1-k)+b*k+f.link*a*b);
}
