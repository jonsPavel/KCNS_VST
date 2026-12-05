 int mural=1;
 void graffiti(Graphics& g){
   if(mural==3){
     for(int j=0;j<2;++j){
        Path a;float y=j?267.f:250.f,dx=j?51.f:62.f;
        a.startNewSubPath(dx,y);a.quadraticTo(184,y-2,368-dx,y+1);
        kc::trace(g,p.lang!=0,j,a,11.8f,dim.withAlpha(.47f));
     }
     return;
   }
   static const char* ru[]={"Математика способна","упорядочить то, что","не может упорядочить","сознание.","А искусство способно","найти смысл в том,","что математика уже","упорядочила."};
   static const char* en[]={"Mathematics can","bring order to what","the mind","cannot.","Art can find meaning","in what mathematics","has already put","in order."};
   for(int j=0;j<8;j++){
     bool right=mural==2&&j>=4;
     float row=mural==2?float(j%4):float(j);
     float x=right?275.f:8.f,y=mural==2?(right?121.f:108.f)+11*row:62.f+11.6f*row+(j>=4?3:0);
     float slope=right?-7.f:mural==2?9.f:13.f-2.9f*row;
     Path a;
     a.startNewSubPath(x+2*std::sin(j*3.7f),y);
     a.quadraticTo(x+54,y+slope*.5f+4.f*std::sin(2.4f*j),x+106,y+slope);
     kc::ink(g,tr(ru[j],en[j]),a,13.5f,(right?lamp:dim).withAlpha(.44f));
   }
 }

