// DW.71-P4b: oros del planner visual; P4 puro no dibuja; NO PASS visual.
// K3: "precipitado-modelo (modelo, no fisico)"; R3: kDesviado no activo;
// R4: extraDraws declarado 1 (trail) + 1 (marcador), frame hasta +2 (medido por lastFrameDrawCalls).
#include "Utils/CuspVisual.h"
#include <cstdio>
#include <string>
static int fail=0; static void check(const char* w,bool ok){ if(!ok)++fail; std::printf("  %-70s [%s]\n",w,ok?"OK":"FAIL"); }
int main(){
    check("OFF -> nada nuevo", !cuspvisual::planFor(false,true,true,true,0).active);
    check("sin captura -> nada (kDesviado no activo)", !cuspvisual::planFor(true,false,true,true,0).active);
    check("fuera presupuesto -> nada", !cuspvisual::planFor(true,true,true,true,400).active);
    cuspvisual::VisualPlan p=cuspvisual::planFor(true,true,false,true,1);
    check("entrante sin pie P2 -> P1-entry no pie", p.active && p.state==cuspvisual::CuspState::kEntrante && p.p1EntryOnly && !p.p3Marker);
    check("extraDraws entrante = 1 (solo trail)", p.extraDraws==1);
    cuspvisual::VisualPlan q=cuspvisual::planFor(true,true,true,true,1);
    check("pie-modelo SOLO visual (no loss-cone)", q.state==cuspvisual::CuspState::kPieModelo);
    check("stateName no dice 'precipitado' a secas", std::string(cuspvisual::stateName(q.state))=="precipitado-modelo (modelo, no fisico)");
    check("P3 marcador separado solo con pie P2", q.p3Marker && !p.p3Marker);
    check("trail corto", q.trail);
    check("presupuesto <=400", q.particleBudget<=cuspvisual::kBudget);
    check("extraDraws pie-modelo+marcador = 2", q.extraDraws==2);
    check("DRAW_GATE aplicable con +N", q.drawGateApplicable && p.drawGateApplicable);
    check("NO PASS visual framePass=false", !q.framePass && !p.framePass);
    check("modelo parametrico no dato", std::string(q.tag).find("no dato medido")!=std::string::npos);
    std::printf("\n%d fallos\n",fail); return fail==0?0:1;
}
