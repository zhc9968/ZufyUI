#pragma once

// The illustrations are ordinary, non-interactive DrawSurface layers. Coordinates
// are DIPs, so they share the gallery's DPI, clip and device-loss handling.
namespace gallery {
inline Color Ink(unsigned rgb) {
    return Color::FromArgb(255, (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255);
}

// Give secondary commands a quiet surface. Explicit button colors and the
// provider picker remain independent, including the stock Fluent option.
class GalleryStyle final : public StyleProvider {
public:
    std::wstring Name() const override { return L"ZufyUI.Showroom"; }
    StyleSnapshot ResolveResources(const StyleQuery& q) const override {
        StyleSnapshot s;
        if (q.part != L"root") return s;
        if (q.controlType == L"Card") {
            s.values[StyleTokens::BorderColor] = Ink(q.dark ? 0x475362 : 0xC7D6DE);
            return s;
        }
        if (q.controlType != L"Button") return s;
        if (q.element && q.element->GetStyleValues().contains(StyleTokens::BackgroundFill)) return s;
        auto fill = [&](unsigned light, unsigned dark) {
            return StyleFill::Solid(Ink(q.dark ? dark : light));
        };
        s.values[StyleTokens::BackgroundFill] = fill(0xE1ECEF,0x304759);
        s.values[StyleTokens::BackgroundFillHover] = fill(0xCDE7E8,0x3F5C6E);
        s.values[StyleTokens::BackgroundFillPressed] = fill(0xB6DCD9,0x176966);
        s.values[StyleTokens::BackgroundFillSelected] = fill(0x99E2CF,0x126D6A);
        s.values[StyleTokens::TextColor] = Ink(q.dark ? 0xECF8FA : 0x183E50);
        s.values[StyleTokens::BorderWidth] = 0.75f;
        s.values[StyleTokens::BorderColor] = Ink(q.dark ? 0x486172 : 0xC6DADC);
        return s;
    }
};

struct Illustration {
    DrawSurface& surface;
    void Box(float x, float y, float w, float h, float r, unsigned color) const {
        surface.AddRoundedRectangle({x, y, w, h}, r, StyleFill::Solid(Ink(color)));
    }
    void Dot(float x, float y, float r, unsigned color) const {
        surface.AddEllipse({x - r, y - r, r * 2, r * 2}, StyleFill::Solid(Ink(color)));
    }
    void Line(float x, float y, float u, float v, unsigned color, float stroke = 1) const {
        surface.AddLine({x,y}, {u,v}, Ink(color), stroke);
    }
    void Shape(std::initializer_list<DrawSurface::PointF> points, unsigned color) const {
        surface.AddPolygon({0, 0, 248, 148}, points, StyleFill::Solid(Ink(color)));
    }
    void Star(float x, float y, float size, unsigned color) const {
        Shape({{x-size,y},{x-1,y-1},{x,y-size},{x+1,y-1},{x+size,y},
               {x+1,y+1},{x,y+size},{x-1,y+1}},color);
    }
    void Harbor() const {
        // A paper-cut sunset, tapering to the edge of the water.
        Dot(151,74,71,0x204868);
        Dot(151,74,62,0x286080);
        Dot(151,74,53,0x3A7997);
        surface.AddEllipse({107,30,88,88}, StyleFill::Linear(0,0,0,1,{
            {0,Ink(0xFFE5A6)}, {0.6f,Ink(0xFFAF79)}, {1,Ink(0xF37663)}}));
        Box(81,52,46,2,1,0xFFEBC1);
        Box(173,64,53,2,1,0xFFEBC1);
        Box(192,60,17,1,0.5f,0xFFEBC1);
        Shape({{25,95},{91,56},{109,76},{124,66},{164,94},{203,72},{232,95}},0x429CAD);
        Shape({{27,95},{91,56},{79,75},{89,73},{57,95}},0x77D8CA);
        Shape({{81,95},{125,80},{147,91},{194,48},{238,95}},0x096375);
        Shape({{144,94},{194,48},{175,76},{178,73},{169,93}},0x27A6A2);
        Shape({{6,95},{62,71},{117,95}},0x0B475C);
        Shape({{219,95},{223,82},{248,95}},0x68C6BC);
        Shape({{6,95},{248,95},{176,137},{90,137}},0x1C627C);
        Shape({{6,95},{248,95},{225,108},{34,108}},0x279298);
        Shape({{121,95},{181,95},{166,103},{174,105},{142,119},{126,115},{139,110},{110,104},{138,100}},0xFBB67E);
        for (int j=0; j<7; ++j) {
            float y=98+j*5.0f;
            Box(118+(j%3)*9.0f,y,56-j*5.0f,1.5f,0.75f,j%2 ? 0x1C627C : 0xFFE4A5);
        }
        Box(18,101,58,1.5f,0.75f,0x7CD5C9);
        Box(178,114,41,1.5f,0.75f,0x7CD5C9);
        Box(64,128,40,1.5f,0.75f,0x7CD5C9);
        Shape({{61,109},{115,109},{104,117},{72,117}},0x091F3A);
        Shape({{65,106},{91,66},{91,106}},0xFFFFEC);
        Shape({{94,106},{94,78},{111,106}},0xFFB077);
        Line(92,66,92,109,0x112C46,1.5f);
        Line(78,120,105,120,0x142E47,2);
        Star(55,33,8,0xFFDF99); Star(233,34,5,0x7DD8D6); Star(25,62,4,0xA9ECE4);
        Dot(78,15,1.6f,0x8DDDD8); Dot(37,24,1.5f,0xFFFFEC); Dot(216,12,2,0xFFBF86);
        for(float i : {0.0f, 12.0f}) {
            Line(136+i,44-i/2,141+i,47-i/2,0x163653,1.5f);
            Line(141+i,47-i/2,146+i,44-i/2,0x163653,1.5f);
        }
    }

    void Mini(int page) const {
        constexpr unsigned paper=0xECFCFF, mint=0x61E2CC, gold=0xFFC47B, navy=0x183654;
        Dot(88,33,30,0x347792);
        Dot(104,19,13,gold);
        Star(24,17,6,paper);
        Star(129,44,5,mint);
        Box(37,11,69,46,5,navy);
        Box(33,8,69,46,5,paper);
        for (int j=0; j<3; ++j) Dot(39+j*5.0f,14,1.6f,j==0?0xF28567:0x5198AB);
        Line(34,19,101,19,0xADD9DF);
        if (page==14 || page==15 || page==16 || page==29) {
            if (page==16) {
                Dot(67,36,14,0x239D97); Dot(67,36,7,paper);
                Shape({{67,36},{67,22},{75,24},{81,31}},gold);
            } else {
                for (int i=0; i<6; ++i) {
                    float x=40+10.0f*i, h=7.0f+((i*7+page)%17);
                    if (page!=15) Box(x,48-h,7,h,2,i%2?0x247B92:0x34B7AA);
                    else if (i) Line(x-10,48-(7.0f+(((i-1)*7+page)%17)),x,48-h,0x247B92,2);
                    if (page==15) Dot(x,48-h,2.8f,0x34B7AA);
                }
            }
        } else if (page==1 || page==2 || page==18) {
            for (int i=0;i<3;++i) {
                float y=26.0f+9*i;
                Box(40,y-1,17.0f+3*i,3,1,0x719CB2);
                if (page==2) {
                    Box(70,y-2,24,5,1,0xB9DFEB);
                    Box(70,y-2,5.0f+7*i,5,1,0x19968E);
                } else {
                    bool on=(page==18 ? i!=0 : i!=1);
                    Box(74,y-3,16,7,3.5f,on?0x168E84:0x9CB9C8);
                    Dot(on?86.5f:77.5f,y+0.5f,2.4f,paper);
                }
            }
        } else if (page==5 || page==24) {
            Box(39,23,56,6,1,0x276280);
            for (int j=0;j<3;++j) for(int i=0;i<3;++i)
                Box(39+19.0f*i,31+6.0f*j,18,5,0.6f,(page==5?j==1:i==0)?0x36B8A9:0xB2D9E6);
        } else if (page==3 || page==6 || page==7 || page==20) {
            Line(47,26,47,45,0x6DA6B5,1.6f);
            for (int i=0;i<2;++i) {
                float y=35.0f+10*i;
                Line(47,y,59,y,0x6DA6B5,1.6f);
                Box(56,y-3,6,6,1,page==7?0x168E84:0x529AB4);
                Box(65,y-2,15.0f+i*5,4,1,0x6699AC);
            }
            Box(43,22,8,8,2,0x0C9489);
            Box(54,24,21,4,1,0x266581);
            if(page==20) Line(80,35,62,45,0xE78856,1.8f);
        } else if (page==9 || page==22 || page==25 || page==28) {
            Box(40,24,45,4,2,0x9FCCD8);
            Box(40,32,29,4,2,0x9FCCD8);
            Box(40,40,38,4,2,0x9FCCD8);
            const float y=page==28?18.0f:26.0f;
            Box(56,y+2,40,21,3,0x22587A);
            Box(54,y,40,21,3,0x20AA9B);
            Dot(61,y+7,3,gold);
            Box(67,y+6,21,2,1,paper);
            Box(60,y+13,18,2,1,mint);
        } else if (page==13) {
            Box(37,21,61,30,3,navy);
            for (int i=0;i<5;++i) {
                float x=(i==0 || i==4)?42.0f:49.0f;
                Box(x,24+i*5.0f,7,2,1,gold);
                Box(x+10,24+i*5.0f,10.0f+i*3,2,1,i%2?paper:mint);
            }
        } else if (page==12 || page==21) {
            Dot(53,36,11,0x179E99);
            Dot(53,36,7,paper);
            Box(67,29,23,4,2,0xBDDCE6);
            Box(67,29,17,4,2,0x179E99);
            Box(67,38,23,4,2,0xBDDCE6);
            Box(67,38,9,4,2,0xE9924B);
        } else if (page==8 || page==19 || page==17 || page==10) {
            Dot(78,29,6,gold);
            Shape({{35,50},{54,25},{77,50}},0x2B908E);
            Shape({{56,50},{81,34},{100,50}},0x54C8B9);
        } else if (page==27) {
            for (int i=0;i<12;++i) Box(42+13.0f*(i%4),23+9.0f*(i/4),10,6,1,i==6?0xFA8358:0x57BAB4);
        } else {
            Box(39,24,15,24,2,0xC3E6E9);
            Box(39,24+7.0f*(page%3),15,7,2,0x27ADA8);
            for(int i=0;i<3;++i)Box(59,25+8.0f*i,18.0f+((page+i*11)%19),4,2,i?0x8FB8CE:0x266581);
        }
        Shape({{88,37},{116,47},{105,50},{111,60},{105,63},{99,53},{93,60}},navy);
        Shape({{87,35},{114,45},{103,48},{109,58},{103,61},{97,51},{91,58}},mint);
    }
};

inline void Decorate(zd::Runtime& runtime) {
    constexpr unsigned colors[]={0x112C46,0x143E59,0x144751,0x353967,0x283D66,
                                  0x153E54,0x433867,0x23425E,0x184758,0x283960};
    for (int i=0; i<6; ++i) {
        if (auto tile = runtime.Native<Card>(L"p00_scene" + std::to_wstring(i))) {
            tile->SetClickEnabled(true);
            tile->SetSurfaceOpacity(0.82f);
        }
    }
    for (int i=0;i<30;++i) {
        const auto id=std::to_wstring(i);
        if(auto banner=runtime.Native<Card>(L"banner"+id)) {
            int group=i==0?0:i<=3?1:i<=7?2:i<=10?3:i<=13?4:i<=17?5:i<=20?6:i<=23?7:i<=27?8:9;
            banner->SetSurfaceOpacity(1.0f);
            banner->SetStyleValue(StyleTokens::BackgroundFill, StyleFill::Linear(0,0,1,0.6f,{
                {0,Ink(colors[group])},{1,Ink(i==0?0x143957:0x245B79)}}));
            banner->SetStyleValue(StyleTokens::BorderWidth,0.0f);
        }
        if(auto art=runtime.Native<DrawSurface>(L"art"+id)) {
            art->SetHitTestVisible(false);
            art->ClearLayers();
            Illustration illustration{*art};
            if(i==0) illustration.Harbor();
            else illustration.Mini(i);
        }
    }
}
} // namespace gallery
