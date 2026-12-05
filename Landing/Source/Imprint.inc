 // Static, parameter-driven geometry. The audio thread never participates.
 void imprint(Graphics& g,int id,float x,float y,float radius,float v,C col){
   Graphics::ScopedSaveState lock(g);
   g.setOrigin(roundToInt(x),roundToInt(y));
   g.reduceClipRegion(id==12?-43:-62,-33,id==12?86:124,62);
   auto stroke=[&](Path& path,float alpha,float w=1.f){
     g.setColour(col.withAlpha(alpha));g.strokePath(path,PathStrokeType(w,PathStrokeType::curved,PathStrokeType::rounded));
   };
   switch(id){
    case 0:case 4:case 5:{
     for(int n=0;n<2;n++){
       Path path;
       for(int k=-60;k<=60;k++){
         float z=float(k);
         float f=id==0?std::sin(z*(.17f+n*(.012f+.09f*v)))*12:
                 id==4?std::pow(.5f+.5f*std::cos(z*(.28f+.63f*v)),4.f)*(12+12*v)-7:
                 (7+16*v)*std::sin(z*.052f+n*.51f+v*4)*std::cos(z*.015f);
         if(id==4&&n)f*= -.45f;
         if(k==-60)path.startNewSubPath(z,f);else path.lineTo(z,f);
       }
       stroke(path,n?.19f:.34f,1.15f);
     } break;
    }
    case 1:{
      for(int j=0;j<9;j++){
        float d=6+18*std::abs(std::sin(1.67f*j))*(.6f+.4f*v);
        for(float s:{-1.f,1.f}){
          float z=s*(radius+6+3.8f*j);
          g.setColour(col.withAlpha(.08f+.27f*(1-j/10.f)+v*.15f));g.drawLine(z-2,-d,z+2,d,1.2f);
        }
      }break;
    }
    case 2:{
      Random scatter(341);
      for(int j=0;j<85+int(v*130);j++){
        float z=scatter.nextFloat()*119-59,b=(scatter.nextFloat()-.5f)*(18+34*v),d=.65f+scatter.nextFloat()*1.35f;
        g.setColour(col.withAlpha(.12f+scatter.nextFloat()*.35f));g.fillEllipse(z,b,d,d);
      } break;
    }
    case 3:case 6:case 7:{
      for(int j=0;j<3;j++){
       float off=j*3.f;
       Path path;
       if(id==3){float bend=6+21*v;path.startNewSubPath(-58,off);path.cubicTo(-29,off-bend*2,29,bend*2+off,58,off);}
       if(id==6){path.startNewSubPath(-59,16+off);path.lineTo(-56,16+off);path.lineTo(-44+94*v,-18+off);path.lineTo(59,-18+off);}
       if(id==7){path.startNewSubPath(-59,-18+off);path.lineTo(-44,-18+off);path.quadraticTo(-39+77*v,15+off,-28+86*v,15+off);path.lineTo(59,15+off);}
       stroke(path,.35f-j*.12f);
      }break;
    }
    case 8:{
      for(int j=0;j<=32;j++){
        float t=j/32.f,a=4.92f*t-2.46f,d=radius+7;
        g.setColour(lamp.darker(.5f).interpolatedWith(ink,t).withAlpha(t<=v?.94f:.38f));
        float h=d+2+5*t;
        g.drawLine(d*std::sin(a),-d*std::cos(a),h*std::sin(a),-h*std::cos(a),2.7f);
      }break;
    }
    case 9:{
      float size=29+22*v;
      g.setGradientFill(ColourGradient(C(0xffd18366).withAlpha(.4f+.34f*v),0,0,panel.withAlpha(0.f),size,0,true));g.fillEllipse(-size,-size,2*size,2*size);
      Path path;
      for(int k=-53;k<=53;k++){
        float z=k*.034f,f=14*std::tanh(z*(1+8*v));
        if(k==-53)path.startNewSubPath(float(k),-f);else path.lineTo(float(k),-f);
      }
      stroke(path,.36f);break;
    }
    case 10:{
      for(int n=3;n>0;n--){
        float dx=n*12.f,sz=radius*(1-.05f*n);
        g.setColour(col.withAlpha((.28f+v*.34f)*(1-.24f*n)));
        g.drawEllipse(dx-sz,-sz,2*sz,2*sz,1.5f);
        g.drawLine(dx,-sz*.38f,dx,-sz*.91f,1.8f);
      }break;
    }
    case 11:{
      for(int n=1;n<=17;n++){
        float k=n/17.f,d=k*(15+29*v),sz=radius*(1-.45f*k);
        g.setColour(bg.withAlpha(.20f));g.fillEllipse(d-sz,-sz,2*sz,2*sz);
        g.setColour(col.withAlpha(.035f+.056f*v));g.drawEllipse(d-sz,-sz,2*sz,2*sz,3.f);
      }break;
    }
    case 12:{
      for(int n=1;n<=4;n++)for(float s:{-1.f,1.f}){
        float d=s*(radius+4+n*4);
        g.setColour(col.withAlpha(v>=n*.2f?.45f:.1f));g.drawLine(d,-n*3.f,d,n*3.f,1.5f);
      }break;
    }
   }
 }
