// DW.71-P4: oros visual honestos; P4 puro no dibuja; NO PASS visual.
#include "Utils/CuspVisual.h"
#include <cstdio>
#include <string>
static int fail=0; static void check(const char* w,bool ok){ if(!ok)++fail; std::printf("  %-70s [%s]\n",w,ok?"OK":"FAIL"); }
int main(){
    check("OFF -> nada nuevo", !cuspvisual::planFor(false,true,true,true,0).active);
    check("sin captura -> nada", !cuspvisual::planFor(true,false,true,true,0).active);
    check("fuera presupuesto -> nada", !cuspvisual::planFor(true,true,true,true,400).active);
    cuspvisual::VisualPlan p=cuspvisual::planFor(true,true,false,true,1);
    check("entrante sin pie P2 -> P1-entry no pie", p.active && p.state==cuspvisual::CuspState::kEntrante && p.p1EntryOnly && !p.p3Marker);
    cuspvisual::VisualPlan q=cuspvisual::planFor(true,true,true,true,1);
    check("precipitado SOLO visual", q.state==cuspvisual::CuspState::kPrecipitado);
    check("P3 marcador separado solo con pie P2", q.p3Marker && !p.p3Marker);
    check("trail corto", q.trail);
    check("presupuesto <=400", q.particleBudget<=cuspvisual::kBudget);
    check("0 glDraw nuevos extraDraws=0", q.extraDraws==0 && !q.drawGateApplicable);
    check("NO PASS visual framePass=false", !q.framePass);
    check("modelo parametrico no dato", std::string(q.tag).find("no dato medido")!=std::string::npos);
    std::printf("\n%d fallos\n",fail); return fail==0?0:1;
}
