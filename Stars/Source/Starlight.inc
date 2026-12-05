 // The two arcs are part of the sky behind the knobs. No hit targets or labels.
 int skyStyle=1;
 void skyInk(Graphics& g,int first,int second,C colour){
   for(int sentence=0;sentence<2;sentence++){
     const int j=sentence?second:first;
     const auto r=area(order[j]);const float w=r.getWidth(),x=r.getX(),y=r.getY()+46;
     const int count=j==12?5:4;
     if(!g.clipRegionIntersects(Rectangle<int>(int(x),int(y)-30,int(w*count),60)))continue;
     Path s;
     s.startNewSubPath(x,y);
     for(int k=0;k<count;k++){
       float dx=x+k*w,dir=((k+sentence)%2==0)?1.f:-1.f;
       float peak=dir>0?29.f:-24.f;
       s.cubicTo(dx+w*.136f,y+peak*.71f,dx+w*.235f,y+peak,dx+.5f*w,y+peak);
       s.cubicTo(dx+w*.765f,y+peak,dx+w*.864f,y+peak*.71f,dx+w,y);
     }
     g.setColour(colour.withAlpha(.092f));g.strokePath(s,PathStrokeType(.65f),AffineTransform::translation(0,2));
     Random points(171+j);
     for(int k=0;k<46;k++){
       const float dx=points.nextFloat()*w*count,dy=points.nextFloat()*42-21;
       float radius=points.nextFloat()*.92f+.36f;
       g.setColour(colour.withAlpha(.12f+.26f*points.nextFloat()));
       g.fillEllipse(x+dx,y+dy,radius,radius);
     }
     kc::trace(g,p.lang!=0,sentence,s,12.7f,colour.withAlpha(.39f));
   }
 }
 void imprint(Graphics& g,int i,float v,float x,float y,float rad,C col){
    Graphics::ScopedSaveState saved(g);
    auto a0=area(i);g.reduceClipRegion(a0.withTrimmedTop(19).withHeight(52).toNearestInt());
    auto tint=[&](float alpha){g.setColour(col.withMultipliedAlpha(alpha));};
    auto ring=[&](float dx,float dy,float r,float strength){tint(strength);g.drawEllipse(x+dx-r,y+dy-r,2*r,2*r,1);};
    auto stroke=[&](Path& path,float alpha){tint(alpha);g.strokePath(path,PathStrokeType(1.f));};
    const float left=x-a0.getWidth()*.46f, span=(x-left)*2;
    switch(i){
    case 21:case 5:case 6: // several near-unison voices, separated as pitch fans out
       for(int q:{-1,1})for(int k=1;k<=(i==5?roundToInt(4*v):2);k++)
           ring(q*(3.f+v*6)*k,q*k*(1+v),rad,.28f/k);
       break;
    case 22:case 23:case 24:
       for(int k=1;k<=3;k++){
          const float offset=(i==23?5+6*v:9)*k,scale=1-.1f*k;
          ring(offset,0,rad*scale,(.22f+.32f*v)*std::pow(i==24?.21f+.74f*v:.63f,float(k-1)));
       }break;
    case 25:case 26:case 27:
       for(int k=1;k<=12;k++){
          float u=k/12.f,amount=i==27?1-v:v,tail=u*(.33f+.67f*amount);
          ring(-(i==26?0:29)*tail,-6*tail,rad*(i==26?1+tail:1-.4f*tail),.24f*(1-u));
       }break;
    case 28:
       for(int k=4;k>0;k--){float r=rad+k*(1.f+v);g.setColour(bg.withAlpha(.22f));
          g.fillEllipse(x-r,y-r+v*k*2,2*r,2*r);}break;
    case 8:{Random noise(3497);for(int k=0;k<18+130*v;k++){
       tint(.13f+.23f*noise.nextFloat());g.fillEllipse(left+span*noise.nextFloat(),y-19+38*noise.nextFloat(),1.3f,1.3f);}break;}
    case 2:case 3:case 4:case 10:
       for(int k=0;k<23;k++){float u=k/22.f,h=3+10*std::exp(-36.f*(u-v)*(u-v));
         g.setColour(blue.interpolatedWith(c,u).withAlpha(.09f+.24f*h/13));g.drawLine(left+u*span,y-h,left+u*span,y+h,1.6f);}break;
    case 13:case 14:case 15:case 16:{
       Path z;z.startNewSubPath(left,y+(i==13?13:i==15?13-26*v:-13));
       if(i==13)z.lineTo(left+span*(.11f+.85f*v),y-13);
       else if(i!=15)z.quadraticTo(left+span*v*.48f,y+13,left+span*(.18f+.82f*v),y+13);
       z.lineTo(left+span,y+(i==13?-13:i==15?13-26*v:13));stroke(z,.34f);break;}
    default:{
       Path z;for(int n=0;n<=80;n++){
          float t=n/80.f,phase=t*6.283185f, amp=5+11*v;
          float f=std::sin(phase*(i==7?.7f:i==17?1+6*v:2));
          if(i<2||i==9)f=std::sin(phase*2+v*std::sin(phase*5)*2);
          if(i==11)f*=std::exp(-3*t);
          if(i==20)f=std::tanh((1+v*6)*f);
          if(n)z.lineTo(left+span*t,y+amp*f);else z.startNewSubPath(left,y+amp*f);
       }stroke(z,.28f);break;}
    }
 }

