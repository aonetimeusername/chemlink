#include "tasks.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define ELECTROLYTE "e.g. molten PbBr2, CuSO4(aq), conc NaCl(aq)"
#define ELECTRODES "e.g. graphite, platinum, copper; else F4"
#define SPECIES "e.g. Cu2+, Cl-, OH-, H2O, Al3+, O2-"
#define EQUATION "e.g. Zn + Cu2+ -> Zn2+ + Cu"
const task_info tasks[T_COUNT] = {
 [T_PRODUCTS]={"Electrolysis: products at each electrode",3,{"Electrolyte","Electrodes (optional)","Concentration (optional)"},{ELECTROLYTE,ELECTRODES,"e.g. dilute, concentrated; else F4"},6,false},
 [T_HALF]={"Half-equation at an electrode",3,{"Ion or substance discharged","Electrode (optional)","Electrolyte (optional)"},{SPECIES,"cathode or anode; else F4",ELECTROLYTE},6,false},
 [T_PLATING]={"Electroplating / purifying a metal",3,{"Object or impure metal","Plating / pure metal","Electrolyte (optional)"},{"e.g. iron spoon, impure copper","e.g. silver, copper, nickel","e.g. AgNO3(aq), CuSO4(aq); else F4"},4,false},
 [T_INDUSTRY]={"Industrial electrolysis",2,{"Process","What to explain (optional)"},{"e.g. aluminium, brine, copper refining","e.g. why cryolite is used; else F4"},2,false},
 [T_FARADAY]={"Electrolysis calculation",5,{"Current","Time","Product or ion","Molar mass / Ar (optional)","Find (optional)"},{"e.g. 2.0 A","e.g. 30 min, 1 h, 965 s","e.g. Cu from Cu2+, Cl2 from Cl-","e.g. 63.5; else F4","e.g. mass, volume at RTP, charge; else F4"},24,false},
 [T_OBSERVE]={"Observations and tests for products",2,{"Electrolysis set-up","Electrodes (optional)"},{ELECTROLYTE,ELECTRODES},2,false},
 [T_OXNUM]={"Oxidation number of an element",2,{"Element","In which species"},{"e.g. Mn, Cr, S, N","e.g. MnO4-, Cr2O7 2-, SO4 2-, NH4+"},0,false},
 [T_REDOX_ID]={"Redox: oxidised, reduced, agents",1,{"Equation"},{EQUATION},0,false},
 [T_BALANCE]={"Balance a redox equation",2,{"Unbalanced equation","Conditions (optional)"},{"e.g. MnO4- + Fe2+ -> Mn2+ + Fe3+","acidic or alkaline; else F4"},2,false},
 [T_IONIC]={"Ionic equation / spectator ions",1,{"Full equation"},{"e.g. Mg + CuSO4 -> MgSO4 + Cu"},0,false},
 [T_DISPLACE]={"Displacement: will it react?",2,{"Metal or halogen added","Solution"},{"e.g. zinc, chlorine water","e.g. CuSO4(aq), KBr(aq)"},0,false},
};

bool task_number_valid(const char *value) { return value && value[0]; }

static const char *given(const char *value,const char *fallback) { return value[0]?value:fallback; }

bool task_prompt(task_id id,const char v[][TASK_VALUE],char *out,size_t size) {
    if(id<0||id>=T_COUNT||size<2)return false;
    out[0]=0;
    switch(id){
    case T_PRODUCTS:snprintf(out,size,"Electrolysis of %s using %s electrodes (%s). List the ions present, state the product at the cathode and at the anode with reasons, give both half-equations with state symbols, and say what remains in the electrolyte.",v[0],given(v[1],"inert (graphite)"),given(v[2],"no extra information"));break;
    case T_HALF:snprintf(out,size,"Write the half-equation for %s at the %s%s%s. Include electrons and state symbols, say whether it is oxidation or reduction, and check charge balance.",v[0],given(v[1],"electrode where it is discharged"),v[2][0]?" during electrolysis of ":"",v[2]);break;
    case T_PLATING:snprintf(out,size,"Describe electroplating/purification: object or impure metal: %s; plating or pure metal: %s; electrolyte: %s. Say which electrode is which, the electrolyte, both half-equations, and what is observed at each electrode.",v[0],v[1],given(v[2],"choose a suitable one"));break;
    case T_INDUSTRY:snprintf(out,size,"Industrial electrolysis: %s. %s Give electrode materials, electrolyte, products, half-equations with state symbols and the key reasons.",v[0],v[1][0]?v[1]:"Explain the main features.");break;
    case T_FARADAY:snprintf(out,size,"Electrolysis calculation: current %s, time %s, product %s.%s%s Find %s. Use Q=It, F=96500 C/mol, moles of electrons, mole ratio from the half-equation, then mass or volume (24 dm3/mol at RTP). Give units and 3 s.f.",v[0],v[1],v[2],v[3][0]?" Molar mass/Ar: ":"",v[3],given(v[4],"the mass or volume of product"));break;
    case T_OBSERVE:snprintf(out,size,"Electrolysis of %s with %s electrodes: describe what is observed at each electrode and in the electrolyte, and give the chemical test and result for each gas produced.",v[0],given(v[1],"inert (graphite)"));break;
    case T_OXNUM:snprintf(out,size,"Find the oxidation number of %s in %s. Show the algebra using the overall charge and the usual values (O -2, H +1, group 1 +1).",v[0],v[1]);break;
    case T_REDOX_ID:snprintf(out,size,"For the reaction %s: assign oxidation numbers, state which species is oxidised and which is reduced, name the oxidising and reducing agents, and give the two half-equations.",v[0]);break;
    case T_BALANCE:snprintf(out,size,"Balance the redox equation %s under %s conditions using half-equations. Show each half-equation, how electrons are equalised, the combined equation, and a charge/atom check.",v[0],given(v[1],"acidic"));break;
    case T_IONIC:snprintf(out,size,"For %s: write the balanced full equation with state symbols, the ionic equation, the spectator ions, and say what is oxidised and reduced if it is redox.",v[0]);break;
    case T_DISPLACE:snprintf(out,size,"Will %s react with %s? Use the reactivity series (or halogen reactivity). If it reacts, give the observation, the ionic equation and what is oxidised and reduced; if not, explain why.",v[0],v[1]);break;
    default:return false;
    }
    return strlen(out)<size-1;
}

int task_calculate(task_id id,const char v[][TASK_VALUE],char *out,size_t size) {
    (void)id;(void)v;if(size)out[0]=0;return 0;
}
