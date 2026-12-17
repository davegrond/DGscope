#include "toolcatalog.h"
#include "toolschematics.h"
#include <QCoreApplication>
#include <algorithm>
#include <cmath>

namespace toolcatalog {
static QString tr(const char *text)
{
    return QCoreApplication::translate("Toolset", text);
}

QList<Calculator> basicCalculators()
{
    return {
        {tr("Wet van Ohm"),"I = U / R      ·      P = U × I",
            {{"U (V)","12"},{"R (Ω)","1000"}}, {tr("Stroom"),tr("Vermogen")}, {"A","W"},
            [](const Values &v) -> Values { return {v[0]/v[1],v[0]*v[0]/v[1]}; }},
        {tr("Spanningsdeler"),"U₂ = U × R₂ / (R₁ + R₂)",
            {{"U (V)","5"},{"R₁ (Ω)","1000"},{"R₂ (Ω)","2000"}}, {tr("Onbelaste uitgang"),tr("Stroom")}, {"V","A"},
            [](const Values &v) -> Values { double i = v[0]/(v[1]+v[2]); return {i*v[2],i}; }},
        {tr("Ledweerstand"),"R = (U − Vf) / I",
            {{tr("Voeding (V)"),"5"},{"Vf (V)","2"},{"I (mA)","10"}}, {tr("Weerstand"),tr("Vermogen in R")}, {"Ω","W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]) return {};
                double i = v[2]/1000;
                return {(v[0]-v[1])/i,(v[0]-v[1])*i};
            }},
        {tr("RC-filter"),"τ = R × C      ·      f = 1 / (2π × τ)",
            {{"R (Ω)","1000"},{"C (nF)","100"}}, {tr("Kantelfrequentie"),tr("Tijdconstante")}, {"Hz","s"},
            [](const Values &v) -> Values { double t = v[0]*v[1]*1e-9; return {1/(2*std::acos(-1.)*t),t}; }},
        {tr("Weerstanden"),"Rₛ = R₁ + R₂      ·      Rₚ = R₁ × R₂ / Rₛ",
            {{"R₁ (Ω)","1000"},{"R₂ (Ω)","1000"}}, {tr("Serie"),tr("Parallel")}, {"Ω","Ω"},
            [](const Values &v) -> Values { return {v[0]+v[1],1/(1/v[0]+1/v[1])}; }},
        {tr("LM317"),"Uuit = 1,25 × (1 + R₂ / R₁)",
            {{"R₁ (Ω)","240"},{"R₂ (Ω)","720"}}, {tr("Uitgang"),tr("Delersstroom")}, {"V","A"},
            [](const Values &v) -> Values { return {1.25*(1+v[1]/v[0]),1.25/v[0]}; }},
        {tr("555 astabiel"),"f = 1,44 / ((R₁ + 2 × R₂) × C)",
            {{"R₁ (kΩ)","10"},{"R₂ (kΩ)","10"},{"C (nF)","100"}}, {tr("Frequentie"),tr("Duty")}, {"Hz","%"},
            [](const Values &v) -> Values {
                double t = (v[0]+2*v[1])*1e3*v[2]*1e-9;
                return {1.44/t,(v[0]+v[1])/(v[0]+2*v[1])*100};
            }},
        {tr("555 monostabiel"),"t = 1,1 × R × C",
            {{"R (kΩ)","100"},{"C (nF)","10"}}, {tr("Puls")}, {"s"},
            [](const Values &v) -> Values { return {1.1*v[0]*1e3*v[1]*1e-9}; }},
        {tr("Zener"),"R = (Uin − Uz) / (Iz + Ilast)",
            {{tr("Ingang (V)"),"12"},{"Uz (V)","5.1"},{"Iz (mA)","5"},{"Ilast (mA)","10"}},
            {tr("Weerstand"),tr("Vermogen in R"),tr("Zenervermogen")}, {"Ω","W","W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]) return {};
                double i = (v[2]+v[3])/1000;
                return {(v[0]-v[1])/i,(v[0]-v[1])*i,v[1]*v[2]/1000};
            }, tr("De ingang moet hoger zijn dan de zenerspanning.")},
        {tr("78xx-koeling"),"P = (Uin − Uuit) × I      ·      η = Uuit / Uin",
            {{tr("Ingang (V)"),"12"},{"Uitgang (V)","5"},{"I (A)","0.5"}},
            {tr("Dissipatie"),tr("Rendement")}, {"W","%"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]) return {};
                return {(v[0]-v[1])*v[2],v[1]/v[0]*100};
            }, tr("De ingang moet hoger zijn dan de uitgang.")},
        {tr("Transistorbasis"),"Ib = Ic / hFE      ·      Rb = (Uin − Ube) / Ib",
            {{tr("Ingang (V)"),"5"},{"Ube (V)","0.7"},{"Ic (mA)","100"},{"hFE","100"}},
            {tr("Basisstroom"),tr("Basisweerstand")}, {"A","Ω"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]) return {};
                double ib = v[2]/1000/v[3];
                return {ib,(v[0]-v[1])/ib};
            }, tr("De ingang moet hoger zijn dan Ube.")},
        {tr("Reactantie"),"Xc = 1 / (2π × f × C)      ·      Xl = 2π × f × L",
            {{"f (Hz)","1000"},{"C (nF)","100"},{"L (mH)","10"}}, {tr("Xc"),tr("Xl")}, {"Ω","Ω"},
            [](const Values &v) -> Values {
                double w = 2*std::acos(-1.)*v[0];
                return {1/(w*v[1]*1e-9),w*v[2]*1e-3};
            }},
        {tr("Transformator"),"Us = Up × Ns / Np      ·      Is = Us / R\nS = Us × Is",
            {{tr("Primair (V)"),"230"},{"Np","1000"},{"Ns","100"},{"Belasting (Ω)","12"}},
            {tr("Secundair"),tr("Stroom"),tr("Vermogen")}, {"V","A","VA"},
            [](const Values &v) -> Values {
                double us = v[0]*v[2]/v[1];
                double is = us/v[3];
                return {us,is,us*is};
            }},
        {tr("Antenne"),"λ = 300 × vf / f      ·      λ/4 en λ/2",
            {{"f (MHz)","100"},{"Verkorting","0.95"}}, {tr("Kwartgolf"),tr("Halvegolf")}, {"m","m"},
            [](const Values &v) -> Values {
                double lambda = 300*v[1]/v[0];
                return {lambda/4,lambda/2};
            }},
        {tr("Accu"),"t = C / I / η",
            {{tr("Capaciteit (mAh)"),"2000"},{"I (mA)","500"},{"Rendement (%)","80"}},
            {tr("Laadtijd"),tr("Laadstroom")}, {"h","A"},
            [](const Values &v) -> Values { return {v[0]/v[1]/(v[2]/100),v[1]/1000}; }},
        {tr("Leds in serie"),"R = (U − n × Vf) / I",
            {{tr("Voeding (V)"),"12"},{"Vf (V)","2"},{"Aantal","3"},{"I (mA)","20"}},
            {tr("Weerstand"),tr("Vermogen in R")}, {"Ω","W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1]*v[2]) return {};
                double i = v[3]/1000;
                return {(v[0]-v[1]*v[2])/i,(v[0]-v[1]*v[2])*i};
            }, tr("De voeding moet hoger zijn dan de leds samen.")},
        {tr("Wheatstone"),"Rx = R₂ × R₃ / R₁",
            {{"R₁ (Ω)","1000"},{"R₂ (Ω)","2000"},{"R₃ (Ω)","1000"}}, {tr("Onbekende"),tr("Verhouding")}, {"Ω","×"},
            [](const Values &v) -> Values { return {v[1]*v[2]/v[0],v[1]/v[0]}; }},
        {tr("Opamp"),"Ainv = −Rf / Rin      ·      Aniet = 1 + Rf / Rin",
            {{"Rin (kΩ)","10"},{"Rf (kΩ)","100"}}, {tr("Inverterend"),tr("Niet-inverterend")}, {"×","×"},
            [](const Values &v) -> Values { return {-v[1]/v[0],1+v[1]/v[0]}; }},
        {tr("Sporenbreedte"),"IPC-2221, buitenlaag: A = (I / (0,048 × ΔT^0,44))^(1/0,725)",
            {{"I (A)","1"},{"ΔT (°C)","10"},{"Koper (µm)","35"}}, {tr("Breedte")}, {"m"},
            [](const Values &v) -> Values {
                double area = std::pow(v[0]/(0.048*std::pow(v[1],0.44)),1/0.725);
                return {area/(v[2]/25.4)*2.54e-5};
            }},
        {tr("Kabelverlies"),"R = 0,0175 × L / A      ·      Uverlies = 2 × I × R",
            {{tr("Lengte (m)"),"10"},{"I (A)","2"},{"Doorsnede (mm²)","1.5"}},
            {tr("Spanningsval"),tr("Kabelweerstand"),tr("Verlies")}, {"V","Ω","W"},
            [](const Values &v) -> Values {
                double r = 2*0.0175*v[0]/v[2];
                double drop = v[1]*r;
                return {drop,r,drop*v[1]};
            }}
    };
}

QList<Calculator> circuitCalculators()
{
    return {
        {tr("Kirchhoff"), QStringLiteral("KVL: I = U / (R₁ + R₂ + R₃)\nKCL: Itot = U/R₁ + U/R₂ + U/R₃"),
            {{"U (V)", "12"}, {"R₁ (Ω)", "100"}, {"R₂ (Ω)", "200"}, {"R₃ (Ω)", "300"}},
            {tr("KVL-stroom"), tr("KCL-stroom")}, {"A", "A"},
            [](const Values &v) -> Values {
                return {v[0] / (v[1] + v[2] + v[3]), v[0] / v[1] + v[0] / v[2] + v[0] / v[3]};
            }, {}, tr("De som van de spanningen in een kring is nul; de som van de stromen in een knooppunt is nul."), nullptr},
        {tr("Condensator"), QStringLiteral("Q = C × U      ·      E = ½ × C × U²"),
            {{"C (µF)", "100"}, {"U (V)", "12"}}, {tr("Lading"), tr("Energie")}, {"C", "J"},
            [](const Values &v) -> Values {
                const double c = v[0] * 1e-6;
                return {c * v[1], 0.5 * c * v[1] * v[1]};
            }, {}, tr("De lading en energie in een condensator bij een vaste spanning."), nullptr},
        {tr("Spoel"), QStringLiteral("L(µH) = µr × r² × N² / (9r + 10l)\nr = (D/2) / 25,4 · l in inch"),
            {{"N", "20"}, {"D (mm)", "10"}, {"l (mm)", "20"}, {"µr", "1"}},
            {tr("Inductie")}, {"H"},
            [](const Values &v) -> Values {
                const double r = (v[1] / 2) / 25.4;
                const double l = v[2] / 25.4;
                const double uh = v[3] * r * r * v[0] * v[0] / (9 * r + 10 * l);
                return {uh * 1e-6};
            }, {}, tr("Wheeler-formule voor een luchtkern; D en l in millimeter."), nullptr},
        {tr("Transformator VA"), QStringLiteral("P = S × cosφ × η      ·      I = S / U"),
            {{"U (V)", "230"}, {"S (VA)", "100"}, {"cosφ", "0.8"}, {"η (%)", "90"}},
            {tr("Actief vermogen"), tr("Stroom")}, {"W", "A"},
            [](const Values &v) -> Values {
                return {v[1] * v[2] * v[3] / 100, v[1] / v[0]};
            }, {}, tr("Schijnbaar vermogen omgerekend naar werkelijk vermogen en stroom."), nullptr},
        {tr("Led op hoogspanning"), QStringLiteral("Xc = √(Vac² − (n × Vf)²) / I\nC = 1 / (2π × f × Xc)"),
            {{"Vac (V)", "230"}, {"f (Hz)", "50"}, {"Vf (V)", "2"}, {"I (mA)", "20"}, {"n", "1"}},
            {tr("Capaciteit"), tr("Reactantie")}, {"F", "Ω"},
            [](const Values &v) -> Values {
                const double vled = v[4] * v[2];
                if (v[0] <= vled)
                    return {};
                const double xc = std::sqrt(v[0] * v[0] - vled * vled) / (v[3] / 1000);
                return {1 / (2 * std::acos(-1.) * v[1] * xc), xc};
            }, tr("De netspanning moet hoger zijn dan de ledspanning."), tr("Let op: de schakeling staat rechtstreeks aan de netspanning."), nullptr},
        {tr("Lading uit hoogspanning"), QStringLiteral("P = Unom × Cbatt × 0,1\nC = P × 26300 / (Uac − Uvol)  [nF]"),
            {{"Uac (V)", "230"}, {"Unom (V)", "12"}, {"Uvol (V)", "14.4"}, {"Cbatt (Ah)", "2"}},
            {tr("Laadvermogen"), tr("C normaal"), tr("C snel")}, {"W", "F", "F"},
            [](const Values &v) -> Values {
                if (v[0] <= v[2])
                    return {};
                const double p = v[1] * v[3] * 0.1;
                const double c = p * 26300 / (v[0] - v[2]) * 1e-9;
                return {p, c, 2 * c};
            }, tr("De netspanning moet hoger zijn dan de laadspanning."), tr("C normaal laadt met 0,1C; C snel is twee keer zo groot."), nullptr},
        {tr("Transformatorloos"), QStringLiteral("C1 = I / (2πf × √(Uin² − Uuit²))\nR2 = Uin × √2 / 3      ·      R3 = 3 / I"),
            {{"Uuit (V)", "12"}, {"Iuit (A)", "0.1"}, {"Uin (V)", "230"}, {"f (Hz)", "50"}},
            {tr("C1"), tr("R2"), tr("R3")}, {"F", "Ω", "Ω"},
            [](const Values &v) -> Values {
                if (v[2] <= v[0])
                    return {};
                const double c = v[1] / (2 * std::acos(-1.) * v[3] * std::sqrt(v[2] * v[2] - v[0] * v[0]));
                return {c, v[2] * std::sqrt(2.0) / 3, 3 / v[1]};
            }, tr("De ingangsspanning moet hoger zijn dan de uitgangsspanning."), tr("Alleen voor kleine stromen; het circuit staat aan de netspanning."), nullptr},
        {tr("Flipflop"), QStringLiteral("f = 1 / (1,38 × R × C)      ·      T = 1,38 × R × C"),
            {{"R (kΩ)", "10"}, {"C (nF)", "100"}},
            {tr("Frequentie"), tr("Periode")}, {"Hz", "s"},
            [](const Values &v) -> Values {
                const double rc = v[0] * 1e3 * v[1] * 1e-9;
                return {1 / (1.38 * rc), 1.38 * rc};
            }, {}, tr("Astabiele flipflop met twee transistoren."), nullptr},
        {tr("TL431"), QStringLiteral("Uuit = (1 + R₁ / R₂) × Vref\nR = (Vi − Uuit) / 10 mA"),
            {{"Vi (V)", "12"}, {"R₁ (kΩ)", "10"}, {"R₂ (kΩ)", "10"}, {"Vref (V)", "2.5"}},
            {tr("Uitgang"), tr("R bescherming")}, {"V", "Ω"},
            [](const Values &v) -> Values {
                const double vo = (1 + v[1] / v[2]) * v[3];
                if (v[0] <= vo)
                    return {};
                return {vo, (v[0] - vo) / 0.010};
            }, tr("De ingang moet hoger zijn dan de uitgang."), tr("De TL431 houdt de referentie op Vref."), nullptr},
        {tr("Stroombegrenzing"), QStringLiteral("Re = (Vz − 0,7) / I\nRb = (Vs − Vz) / (3 × I / hFE + 5 mA)"),
            {{"Vs (V)", "12"}, {"I (mA)", "100"}, {"Vz (V)", "5.1"}, {"hFE", "100"}},
            {"Re", tr("Rbias")}, {"Ω", "Ω"},
            [](const Values &v) -> Values {
                if (v[2] <= 0.7 || v[0] <= v[2])
                    return {};
                const double re = (v[2] - 0.7) / (v[1] / 1000);
                const double rb = (v[0] - v[2]) / ((3 * (v[1] / v[3]) + 5) / 1000);
                return {re, rb};
            }, tr("De zenerspanning moet boven 0,7 V en onder Vs liggen."), tr("De transistor begrenst de stroom door de belasting."), nullptr},
        {tr("Transistorregelaar"), QStringLiteral("Vz = Vo + 0,7 · Ib = Io / 50\nRbias = (Vs − Vz) / (Ib + 10 mA)\nPz = Vz × (Ib + 10 mA)"),
            {{"Vs (V)", "12"}, {"Vo (V)", "5"}, {"Io (mA)", "500"}},
            {"Vz", tr("Rbias"), tr("Zenervermogen")}, {"V", "Ω", "W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1] + 0.7)
                    return {};
                const double vz = v[1] + 0.7;
                const double total = (v[2] / 50 + 10) / 1000;
                return {vz, (v[0] - vz) / total, vz * total};
            }, tr("De ingang moet hoger zijn dan Vz."), tr("Zener en transistor als emittervolger; de zener ligt 0,7 V boven de uitgang."), nullptr},
        {tr("Stroomspiegel"), QStringLiteral("Iref = (Vi − Ube) / Rbias\nIuit = Iref × β / (β + 2)"),
            {{"Vi (V)", "12"}, {"Ube (V)", "0.7"}, {"Rbias (kΩ)", "10"}, {"β", "100"}},
            {"Iref", "Iuit"}, {"A", "A"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1])
                    return {};
                const double iref = (v[0] - v[1]) / (v[2] * 1000);
                return {iref, iref * v[3] / (v[3] + 2)};
            }, tr("De voedingsspanning moet hoger zijn dan Ube."), tr("Twee transistoren met gelijke basis-emitterspanning."), nullptr},
        {tr("Acculader"), QStringLiteral("I = Cbatt / n\nR1 = (Vs − Vmax) / I\nP = (Vs − Vmax) × I"),
            {{"Vs (V)", "15"}, {"Vmax (V)", "13.8"}, {"Cbatt (Ah)", "2"}, {"n (C/n)", "10"}},
            {tr("Laadstroom"), tr("R1"), tr("Vermogen in R1")}, {"A", "Ω", "W"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1])
                    return {};
                const double i = v[2] / v[3];
                return {i, (v[0] - v[1]) / i, (v[0] - v[1]) * i};
            }, tr("De voedingsspanning moet hoger zijn dan de acculaadspanning."), tr("Eenvoudige laadweerstand met een laadstroom van C/n."), nullptr},
        {tr("LM3xx-acculader"), QStringLiteral("I = Cap / n · Rs = 1,25 / I\nR2 = 240 × (Uit / 1,25 − 1)\nVinmin = Uit + 2,5 + 1,25"),
            {{"Uit (V)", "14.4"}, {"Cap (Ah)", "2"}, {"n (C/n)", "10"}},
            {tr("Laadstroom"), tr("Rs"), tr("R2"), tr("Minimale ingang")}, {"A", "Ω", "Ω", "V"},
            [](const Values &v) -> Values {
                if (v[0] <= 1.25)
                    return {};
                const double i = v[1] / v[2];
                return {i, 1.25 / i, 240 * (v[0] / 1.25 - 1), v[0] + 2.5 + 1.25};
            }, tr("De uitgangsspanning moet hoger zijn dan 1,25 V."), tr("LM317 of LM338 als stroombron met 240 Ω tussen uitgang en ADJ."), nullptr},
        {tr("BJT-verzadiging"), QStringLiteral("Ic = Ib × β\nVce = Vcc − Ic × Rc"),
            {{"Vcc (V)", "12"}, {"Rc (Ω)", "1000"}, {"Ib (µA)", "100"}, {"β", "100"}},
            {"Ic", "Vce"}, {"A", "V"},
            [](const Values &v) -> Values {
                const double raw = v[2] * 1e-6 * v[3];
                const double vce = v[0] - raw * v[1];
                if (vce <= 0.2)
                    return {v[0] / v[1], 0.1};
                return {raw, vce};
            }, {}, tr("Bij Vce ≤ 0,2 V raakt de transistor in verzadiging."),
            [](const Values &v) -> QString {
                const double ic = v[2] * 1e-6 * v[3];
                if (ic <= 0)
                    return tr("Afgeknepen");
                return v[0] - ic * v[1] <= 0.2 ? tr("Verzadigd") : tr("Actief");
            }},
        {tr("MOSFET"), QStringLiteral("Vgs = Vctrl × Rp / (Rg + Rp)\nId = Vdd / (Rload + Rdson)\nP = Id² × Rdson"),
            {{"Vctrl (V)", "5"}, {"Rg (Ω)", "100"}, {"Rp (Ω)", "10000"}, {"Vth (V)", "2"}, {"Vgson (V)", "4.5"}, {"Rdson (mΩ)", "50"}, {"Vdd (V)", "12"}, {"Rload (Ω)", "10"}},
            {"Vgs", "Id", "Uload", tr("Verlies")}, {"V", "A", "V", "W"},
            [](const Values &v) -> Values {
                const double vgs = v[0] * v[2] / (v[1] + v[2]);
                if (vgs < v[3])
                    return {vgs, 0.0, 0.0, 0.0};
                double ron = v[5] / 1000;
                if (vgs < v[4]) {
                    const double k = (vgs - v[3]) / (v[4] - v[3]);
                    ron /= k * k;
                }
                const double id = v[6] / (v[7] + ron);
                return {vgs, id, id * v[7], id * id * ron};
            }, tr("Vgson moet hoger zijn dan Vth."), tr("Tussen Vth en Vgson schaalt de weerstand kwadratisch."),
            [](const Values &v) -> QString {
                const double vgs = v[0] * v[2] / (v[1] + v[2]);
                if (vgs < v[3])
                    return tr("Uit");
                if (vgs < v[4])
                    return tr("Lineair");
                return tr("Volledig aan");
            }},
        {tr("Hoog/laagdoorlaat"), QStringLiteral("fc = 1 / (2π × R × C)      ·      τ = R × C"),
            {{"R (Ω)", "1000"}, {"C (nF)", "100"}},
            {tr("Kantelfrequentie"), tr("Tijdconstante")}, {"Hz", "s"},
            [](const Values &v) -> Values {
                const double tau = v[0] * v[1] * 1e-9;
                return {1 / (2 * std::acos(-1.) * tau), tau};
            }, {}, tr("Laagdoorlaat: R in serie en C naar massa. Hoogdoorlaat: C in serie en R naar massa."), nullptr},
        {tr("Schmitt-trigger"), QStringLiteral("Vutp = +Uit × R₂ / (R₁ + R₂)\nVltp = −Uit × R₂ / (R₁ + R₂)\nH = Vutp − Vltp"),
            {{"Uit (V)", "5"}, {"R₁ (kΩ)", "10"}, {"R₂ (kΩ)", "10"}},
            {tr("Bovenste drempel"), tr("Onderste drempel"), tr("Hysterese")}, {"V", "V", "V"},
            [](const Values &v) -> Values {
                const double high = v[0] * v[2] / (v[1] + v[2]);
                return {high, -high, 2 * high};
            }, {}, tr("Positieve terugkoppeling maakt twee schakeldrempels."), nullptr},
        {tr("Signaalgenerator"), QStringLiteral("T = 1 / f      ·      tpuls = T × duty / 100"),
            {{"f (Hz)", "1000"}, {"Duty (%)", "50"}, {"Amplitude (Vpp)", "5"}},
            {tr("Periode"), tr("Pulsbreedte"), tr("Amplitude")}, {"s", "s", "Vpp"},
            [](const Values &v) -> Values {
                if (v[1] > 100)
                    return {};
                const double period = 1 / v[0];
                return {period, period * v[1] / 100, v[2]};
            }, tr("De duty moet tussen 0 en 100 % liggen."), tr("Blokgolf met instelbare frequentie, duty en amplitude."), nullptr},
        {tr("Darlington/Sziklai"), QStringLiteral("hFE,tot = hFE₁ × hFE₂\nIb(Darlington) = (Vin − 1,4) / R\nIb(Sziklai) = (Vin − 0,7) / R"),
            {{"hFE₁", "100"}, {"hFE₂", "50"}, {"Vin (V)", "5"}, {"R (Ω)", "1000"}},
            {tr("Versterking"), tr("Darlington Ib"), tr("Sziklai Ib")}, {"×", "A", "A"},
            [](const Values &v) -> Values {
                if (v[2] <= 1.4)
                    return {};
                return {v[0] * v[1], (v[2] - 1.4) / v[3], (v[2] - 0.7) / v[3]};
            }, tr("De ingangsspanning moet boven 1,4 V liggen."), tr("Darlington heeft twee Ube-overgangen; Sziklai één."), nullptr},
        {tr("Long-tailed pair"), QStringLiteral("Itail = (Vp − 0,7) / R₁ · Ic = Itail / 2\nVt = kT / q · gm = Ic / Vt · Ad = gm × R₂\nAc = R₂ / (2R₁) · CMRR = 20 log(Ad / Ac)\nUuit = ΔVin × Ad"),
            {{"Vp (V)", "12"}, {"R₁ (kΩ)", "10"}, {"R₂ (kΩ)", "10"}, {"ΔVin (mV)", "10"}, {"Temperatuur (°C)", "25"}},
            {tr("Tailstroom"), tr("Ic per helft"), tr("Steilheid gm"), "Ad", "Ac", "CMRR", tr("Uitgang")}, {"A", "A", "S", "×", "×", "dB", "V"},
            [](const Values &v) -> Values {
                if (v[0] <= 0.7)
                    return {};
                const double it = (v[0] - 0.7) / (v[1] * 1000);
                const double ic = it / 2;
                const double vt = 1.38e-23 * (v[4] + 273.15) / 1.6e-19;
                const double gm = ic / vt;
                const double ad = gm * v[2] * 1000;
                const double ac = v[2] / (2 * v[1]);
                return {it, ic, gm, ad, ac, 20 * std::log10(ad / ac), v[3] / 1000 * ad};
            }, tr("Vp moet hoger zijn dan 0,7 V."), tr("Differentiële trap; de temperatuur wordt omgerekend naar kelvin."), nullptr},
        {tr("Buck-boost"), QStringLiteral("D = Uuit / (Vin + Uuit)\nL = Vin × D / (0,3 × Iuit × f)\nC = Iuit × D / (f × 0,01 × Uuit)"),
            {{"Vin (V)", "12"}, {"Uuit (V)", "5"}, {"Iuit (A)", "1"}, {"f (kHz)", "100"}},
            {tr("Duty"), "L", "C"}, {"%", "H", "F"},
            [](const Values &v) -> Values {
                const double d = v[1] / (v[0] + v[1]);
                const double l = v[0] * d / (0.3 * v[2] * v[3] * 1000);
                const double c = v[2] * d / (v[3] * 1000 * 0.01 * v[1]);
                return {d * 100, l, c};
            }, {}, tr("Inverterende buck-boost; rimpel 30 % op de spoelstroom en 1 % op de uitgangsspanning."), nullptr},
        {tr("Kabeldiameter"), QStringLiteral("I = P / (U × cosφ)\nA = 2 × L × P / (56 × 0,03 × U² × cosφ)\nIzekering ≥ 1,25 × I"),
            {{"P (W)", "2000"}, {"U (V)", "230"}, {"L (m)", "20"}, {"cosφ", "1"}},
            {tr("Stroom"), tr("Doorsnede"), tr("Zekering")}, {"A", "mm²", "A"},
            [](const Values &v) -> Values {
                const double i = v[0] / (v[1] * v[3]);
                const double a = 2 * v[2] * v[0] / (56 * 0.03 * v[1] * v[1] * v[3]);
                static const double standard[] = {0.5, 1, 2, 3, 4, 5, 6, 8, 10, 16, 20, 25, 32, 40, 50, 63, 80, 100, 125, 160, 200};
                double fuse = standard[sizeof(standard) / sizeof(standard[0]) - 1];
                for (double f : standard)
                    if (f >= i * 1.25) {
                        fuse = f;
                        break;
                    }
                return {i, a, fuse};
            }, {}, tr("3 % spanningsval over koper (56 m/Ω·mm²); zekering is de eerstvolgende standaardwaarde."), nullptr},
        {tr("Elektronisch filter"), QStringLiteral("fc = 1 / (2π × R × C)\nfr = 1 / (2π × √(L × C))\nZ₀ = √(L / C)"),
            {{"R (Ω)", "100"}, {"L (mH)", "10"}, {"C (µF)", "100"}},
            {tr("Kantelfrequentie RC"), tr("Resonantie LC"), "Z₀"}, {"Hz", "Hz", "Ω"},
            [](const Values &v) -> Values {
                const double fc = 1 / (2 * std::acos(-1.) * v[0] * v[2] * 1e-6);
                const double l = v[1] * 1e-3;
                const double c = v[2] * 1e-6;
                const double fr = 1 / (2 * std::acos(-1.) * std::sqrt(l * c));
                return {fc, fr, std::sqrt(l / c)};
            }, {}, tr("RC-filter, LC-resonantie en karakteristieke impedantie."), nullptr},
        {tr("Toroidkern"), QStringLiteral("N = √(L / AL)  (afronden naar boven)\nAe = (OD − ID) × H / 2\nle = π × (OD + ID) / 2"),
            {{"L (µH)", "100"}, {"AL (nH/N²)", "100"}, {"OD (mm)", "25"}, {"ID (mm)", "14"}, {"H (mm)", "10"}},
            {tr("Windingen"), "Ae", "le"}, {"×", "mm²", "mm"},
            [](const Values &v) -> Values {
                if (v[2] <= v[3])
                    return {};
                const double n = std::ceil(std::sqrt(v[0] * 1000 / v[1]));
                return {n, (v[2] - v[3]) * v[4] / 2, std::acos(-1.) * (v[2] + v[3]) / 2};
            }, tr("De buitendiameter moet groter zijn dan de binnendiameter."), tr("L in µH en AL in nH/N²; afmetingen in mm."), nullptr},
        {tr("Koellichaam"), QStringLiteral("Rth = (Tj − Ta) / Pd − Rjc − Rcs\nOppervlak = (50 / Rth)²"),
            {{"Tj (°C)", "125"}, {"Ta (°C)", "25"}, {"Pd (W)", "20"}, {"Rjc (°C/W)", "1.5"}, {"Rcs (°C/W)", "0.5"}},
            {"Rth", tr("Oppervlak")}, {"°C/W", "cm²"},
            [](const Values &v) -> Values {
                const double rth = (v[0] - v[1]) / v[2] - v[3] - v[4];
                if (rth <= 0)
                    return {};
                return {rth, std::pow(50 / rth, 2)};
            }, tr("De gekozen koeling is niet voldoende."), tr("Rth is de maximaal toegestane thermische weerstand van het koellichaam."), nullptr}
    };
}

QList<Calculator> measurementCalculators()
{
    return {
        {tr("Impedantie/fase"), QStringLiteral("Z = √(R² + (Xl − Xc)²) · φ = atan((Xl − Xc) / R)\nXc = 1 / (2πfC) · Xl = 2πfL"),
            {{"R (Ω)","1000"},{"C (nF)","100"},{"L (mH)","10"},{"f (Hz)","1000"}},
            {tr("Impedantie"),QStringLiteral("φ"),QStringLiteral("Xc"),QStringLiteral("Xl")}, {"Ω","°","Ω","Ω"},
            [](const Values &v) -> Values {
                const double w = 2 * std::acos(-1.) * v[3];
                const double xc = 1 / (w * v[1] * 1e-9);
                const double xl = w * v[2] * 1e-3;
                const double x = xl - xc;
                return {std::hypot(v[0], x), std::atan2(x, v[0]) * 180 / std::acos(-1.), xc, xl};
            }, {}, tr("Serie R, C en L; hoek in graden.")},
        {tr("RC-laadcurve"), QStringLiteral("Uc = U × (1 − e^(−t/τ)) · τ = R × C · 5τ"),
            {{"U (V)","5"},{"R (Ω)","10000"},{"C (µF)","100"},{"t (ms)","500"}},
            {tr("Spanning"),tr("Geladen"),QStringLiteral("τ"),QStringLiteral("5τ")}, {"V","%","s","s"},
            [](const Values &v) -> Values {
                const double tau = v[1] * v[2] * 1e-6;
                const double uc = v[0] * (1 - std::exp(-v[3] * 1e-3 / tau));
                return {uc, uc / v[0] * 100, tau, 5 * tau};
            }, {}, tr("Eerste orde opladen vanaf 0 V.")},
        {tr("LC-kring"), QStringLiteral("fr = 1 / (2π√(LC)) · Q = (1/R)√(L/C)\nBW = fr / Q · ζ = R/2 × √(C/L)"),
            {{"R (Ω)","10"},{"L (mH)","10"},{"C (nF)","100"}},
            {QStringLiteral("fr"),QStringLiteral("Q"),QStringLiteral("BW"),QStringLiteral("ζ")}, {"Hz","×","Hz","×"},
            [](const Values &v) -> Values {
                const double l = v[1] * 1e-3, c = v[2] * 1e-9;
                const double fr = 1 / (2 * std::acos(-1.) * std::sqrt(l * c));
                const double q = std::sqrt(l / c) / v[0];
                return {fr, q, fr / q, v[0] / 2 * std::sqrt(c / l)};
            }, {}, tr("Serie-RLC; Q en bandbreedte gelden rond resonantie.")},
        {tr("C/L-netwerk"), QStringLiteral("Cs = 1 / (1/C₁ + 1/C₂ + 1/C₃) · Cp = C₁ + C₂ + C₃\nLs = L₁ + L₂ + L₃ · Lp = 1 / (1/L₁ + 1/L₂ + 1/L₃)"),
            {{"C₁ (nF)","100"},{"C₂ (nF)","100"},{"C₃ (nF)","100"},{"L₁ (mH)","10"},{"L₂ (mH)","10"},{"L₃ (mH)","10"}},
            {tr("C serie"),tr("C parallel"),tr("L serie"),tr("L parallel")}, {"F","F","H","H"},
            [](const Values &v) -> Values {
                const double c1 = v[0] * 1e-9, c2 = v[1] * 1e-9, c3 = v[2] * 1e-9;
                const double l1 = v[3] * 1e-3, l2 = v[4] * 1e-3, l3 = v[5] * 1e-3;
                return {1 / (1 / c1 + 1 / c2 + 1 / c3), c1 + c2 + c3,
                        l1 + l2 + l3, 1 / (1 / l1 + 1 / l2 + 1 / l3)};
            }, {}, tr("Drie condensatoren en drie spoelen tegelijk.")},
        {tr("Belaste deler"), QStringLiteral("R₂' = R₂ ∥ Rlast · Uuit = U × R₂' / (R₁ + R₂')\nI = U / (R₁ + R₂')"),
            {{"U (V)","12"},{"R₁ (Ω)","1000"},{"R₂ (Ω)","2000"},{"Rlast (Ω)","10000"}},
            {tr("Uitgang"),tr("Totaalstroom"),tr("Laststroom"),tr("Lastvermogen")}, {"V","A","A","W"},
            [](const Values &v) -> Values {
                const double rp = v[2] * v[3] / (v[2] + v[3]);
                const double uout = v[0] * rp / (v[1] + rp);
                return {uout, v[0] / (v[1] + rp), uout / v[3], uout * uout / v[3]};
            }, {}, tr("De belasting staat parallel aan R₂.")},
        {tr("Stroom-shunt"), QStringLiteral("Rsh = Vsh / I · P = Vsh × I · A = Vref / Vsh"),
            {{tr("Stroom (A)"),"2"},{tr("Shunt (mV)"),"100"},{"Vref (V)","3.3"}},
            {tr("Shuntweerstand"),tr("Vermogen"),tr("Versterking")}, {"Ω","W","×"},
            [](const Values &v) -> Values {
                const double vsh = v[1] / 1000;
                return {vsh / v[0], vsh * v[0], v[2] / vsh};
            }, {}, tr("Kies Vsh en Vref voor de ADC; de versterking is Vref / Vsh.")},
        {tr("Sallen-Key"), QStringLiteral("f = 1 / (2π × R × C) · Q = 1 / (3 − K) · K = 1 + Rf/Rg"),
            {{"R (kΩ)","10"},{"C (nF)","10"},{"K","1.5"}},
            {tr("Kantelfrequentie"),QStringLiteral("Q"),tr("Rf/Rg")}, {"Hz","×","×"},
            [](const Values &v) -> Values {
                if (v[2] < 1 || v[2] >= 3)
                    return {};
                return {1 / (2 * std::acos(-1.) * v[0] * 1e3 * v[1] * 1e-9), 1 / (3 - v[2]), v[2] - 1};
            }, tr("Kies een versterking tussen 1 en 3."), tr("Gelijke R en C; laagdoorlaat en hoogdoorlaat hebben dezelfde kantelfrequentie.")},
        {tr("Differentieversterker"), QStringLiteral("A = Rf / Rin · Zin ≈ 2 × Rin\nCMRR ≈ 20 log((1 + A) / (4 × tol))"),
            {{"Rin (kΩ)","10"},{"Rf (kΩ)","100"},{tr("Tolerantie (%)"),"1"}},
            {tr("Versterking"),tr("Ingangsimpedantie"),tr("CMRR (worst)")}, {"×","Ω","dB"},
            [](const Values &v) -> Values {
                const double gain = v[1] / v[0];
                const double tolerance = v[2] / 100;
                return {gain, 2 * v[0] * 1000, 20 * std::log10((1 + gain) / (4 * tolerance))};
            }, {}, tr("Ideale gelijke weerstandsparen; CMRR is het slechtste geval bij de gekozen tolerantie.")},
        {tr("Opamp-snelheid"), QStringLiteral("fBW = GBW / A · fFP = SR / (π × Upp)\nfmax = min(fBW, fFP)"),
            {{"GBW (MHz)","1"},{"Slew rate (V/µs)","0.5"},{"Uitgang (Vpp)","10"},{tr("Versterking"),"1"}},
            {tr("Klein-signaal BW"),tr("Full-power BW"),tr("Max frequentie")}, {"Hz","Hz","Hz"},
            [](const Values &v) -> Values {
                const double bw = v[0] * 1e6 / v[3];
                const double fp = v[1] * 1e6 / (std::acos(-1.) * v[2]);
                return {bw, fp, qMin(bw, fp)};
            }, {}, tr("Klein-signaalbandbreedte uit GBW; full-power-bandbreedte uit slew rate en Vpp.")},
        {tr("I²C-pull-up"), QStringLiteral("Rmin = (Vdd − VOL) / IOL · Rmax = tr / (0,8473 × Cb)"),
            {{"Vdd (V)","3.3"},{"VOL (V)","0.4"},{"IOL (mA)","3"},{"Cbus (pF)","100"},{"tr max (ns)","300"}},
            {tr("Min pull-up"),tr("Max pull-up"),tr("Middenwaarde")}, {"Ω","Ω","Ω"},
            [](const Values &v) -> Values {
                if (v[0] <= v[1])
                    return {};
                const double rmin = (v[0] - v[1]) / (v[2] / 1000);
                const double rmax = v[4] * 1e-9 / (0.8473 * v[3] * 1e-12);
                return {rmin, rmax, std::sqrt(rmin * rmax)};
            }, tr("Vdd moet hoger zijn dan VOL."), {},
            [](const Values &v) -> QString {
                const double rmin = (v[0] - v[1]) / (v[2] / 1000);
                const double rmax = v[4] * 1e-9 / (0.8473 * v[3] * 1e-12);
                return rmin > rmax ? tr("Geen geldige pull-up: verlaag Cbus of tr.")
                                   : tr("Kies een waarde tussen Rmin en Rmax.");
            }},
        {tr("ADC-ingang"), QStringLiteral("LSB = Vref / 2^bits · Uin = Vin × R₂ / (R₁ + R₂)\nStappen = Uin / LSB · Iin = Vin / (R₁ + R₂)"),
            {{"Vref (V)","3.3"},{"Bits","12"},{"R₁ (kΩ)","10"},{"R₂ (kΩ)","10"},{"Vin (V)","5"}},
            {QStringLiteral("LSB"),tr("ADC-ingang"),tr("Stappen"),tr("Ingangsstroom")}, {"V","V","×","A"},
            [](const Values &v) -> Values {
                const double lsb = v[0] / std::pow(2.0, v[1]);
                const double uin = v[4] * v[3] / (v[2] + v[3]);
                return {lsb, uin, uin / lsb, v[4] / ((v[2] + v[3]) * 1000)};
            }, {}, tr("Spanningsdeler vóór de ADC; Bits is het aantal bits van de ADC.")},
        {tr("Buck-converter"), QStringLiteral("D = Uuit / Uin · L = (Uin − Uuit) × D / (0,3 × Iuit × f)\nC = Iuit × D / (f × 0,01 × Uuit) · P = Uuit × Iuit"),
            {{"Vin (V)","12"},{"Vout (V)","5"},{"Iout (A)","1"},{"f (kHz)","100"}},
            {QStringLiteral("Duty"),QStringLiteral("L"),QStringLiteral("C"),tr("Vermogen")}, {"%","H","F","W"},
            [](const Values &v) -> Values {
                if (v[1] >= v[0])
                    return {};
                const double d = v[1] / v[0];
                return {d * 100, (v[0] - v[1]) * d / (0.3 * v[2] * v[3] * 1000),
                        v[2] * d / (v[3] * 1000 * 0.01 * v[1]), v[1] * v[2]};
            }, tr("De uitgangsspanning moet lager zijn dan de ingangsspanning."),
            tr("Continue geleiding; 30 % spoelrimpel en 1 % uitgangsrimpel.")},
        {tr("Boost-converter"), QStringLiteral("D = 1 − Uin / Uuit · L = Uin × D / (0,3 × Iuit × f)\nC = Iuit × D / (f × 0,01 × Uuit) · P = Uuit × Iuit"),
            {{"Vin (V)","5"},{"Vout (V)","12"},{"Iout (A)","1"},{"f (kHz)","100"}},
            {QStringLiteral("Duty"),QStringLiteral("L"),QStringLiteral("C"),tr("Vermogen")}, {"%","H","F","W"},
            [](const Values &v) -> Values {
                if (v[1] <= v[0])
                    return {};
                const double d = 1 - v[0] / v[1];
                return {d * 100, v[0] * d / (0.3 * v[2] * v[3] * 1000),
                        v[2] * d / (v[3] * 1000 * 0.01 * v[1]), v[1] * v[2]};
            }, tr("De uitgangsspanning moet hoger zijn dan de ingangsspanning."),
            tr("Continue geleiding; 30 % spoelrimpel en 1 % uitgangsrimpel.")},
        {tr("Gelijkrichter"), QStringLiteral("Udc ≈ √2 × Urms − 1,4 · ΔU = I / (2fC)\nPIV = √2 × Urms · P = Udc × I"),
            {{tr("Secundair (Vrms)"),"12"},{"f (Hz)","50"},{tr("Belasting (A)"),"1"},{"C (µF)","2200"}},
            {tr("Gelijkspanning"),tr("Rimpel"),tr("Brug-PIV"),tr("Vermogen")}, {"V","V","V","W"},
            [](const Values &v) -> Values {
                const double udc = std::sqrt(2.0) * v[0] - 1.4;
                if (udc <= 0)
                    return {};
                return {udc, v[2] / (2 * v[1] * v[3] * 1e-6), std::sqrt(2.0) * v[0], udc * v[2]};
            }, tr("De secundaire spanning is te laag voor de brugcel."),
            tr("Brugcel met 1,4 V diodeverlies; rimpel bij volledige belasting.")},
        {tr("MOSFET-gate"), QStringLiteral("Igem = Qg × f · P = Qg × Vgs × f\nIgpiek = Vgs / Rg · τ = Rg × Ciss"),
            {{"Qg (nC)","20"},{"Vgs (V)","10"},{"Rg (Ω)","10"},{"f (kHz)","100"},{"Ciss (nF)","1"}},
            {tr("Gem. stroom"),tr("Gateverlies"),tr("Piekstroom"),tr("RC-tijd")}, {"A","W","A","s"},
            [](const Values &v) -> Values {
                const double f = v[3] * 1000;
                return {v[0] * 1e-9 * f, v[0] * 1e-9 * v[1] * f, v[1] / v[2], v[2] * v[4] * 1e-9};
            }, {}, tr("Gemiddelde stroom en vermogen; piekstroom via Rg.")},
        {tr("Spoelverzadiging"), QStringLiteral("Bmax = L × I / (N × Ae) · Imax = Bsat × N × Ae / L\nVulling = Bmax / Bsat"),
            {{"L (µH)","100"},{"Ipiek (A)","2"},{"N","20"},{"Ae (mm²)","50"},{"Bsat (T)","0.3"}},
            {QStringLiteral("Bmax"),tr("Max stroom"),tr("Vulling")}, {"T","A","%"},
            [](const Values &v) -> Values {
                const double l = v[0] * 1e-6, ae = v[3] * 1e-6;
                const double b = l * v[1] / (v[2] * ae);
                return {b, v[4] * v[2] * ae / l, b / v[4] * 100};
            }, {}, tr("Ae is het effectieve kerndoorsnede-oppervlak; Bsat de verzadigingsinductie.")},
        {tr("RC-snubber"), QStringLiteral("R = √(L/C) · Csnub = 3 × C · P ≈ Csnub × U² × f"),
            {{"L (µH)","100"},{"C (pF)","100"},{"U (V)","24"},{"f (kHz)","100"}},
            {tr("Weerstand"),tr("Condensator"),tr("Vermogen")}, {"Ω","F","W"},
            [](const Values &v) -> Values {
                const double c = 3 * v[1] * 1e-12;
                return {std::sqrt(v[0] * 1e-6 / (v[1] * 1e-12)), c, c * v[2] * v[2] * v[3] * 1000};
            }, {}, tr("Benadering voor een RC-snubber over een schakelaar of diode.")},
        {tr("TVS-beveiliging"), QStringLiteral("Ppp = Vc × Ipp · Vbr ≈ 1,1 × Vwm · marge = Vc / Vwm"),
            {{tr("Werkspanning (V)"),"12"},{tr("Klemspanning (V)"),"20"},{tr("Piekstroom (A)"),"5"}},
            {tr("Piekvermogen"),tr("Marge Vwm → Vc"),tr("Vbr-richtwaarde")}, {"W","×","V"},
            [](const Values &v) -> Values {
                if (v[1] <= v[0])
                    return {};
                return {v[1] * v[2], v[1] / v[0], 1.1 * v[0]};
            }, tr("De klemspanning moet hoger zijn dan de werkspanning."),
            tr("Vwm is de maximale bedrijfsspanning; Vbr is een richtwaarde.")},
        {tr("Inschakelstroom"), QStringLiteral("Ipk = U / Rcold · I²t ≈ ½ × C × U² / Rcold\nE = ½ × C × U² · Ppk = U² / Rcold"),
            {{"U (V)","12"},{"C (µF)","1000"},{"Rcold (Ω)","10"}},
            {tr("Piekstroom"),QStringLiteral("I²t"),tr("Energie"),tr("Piekvermogen")}, {"A","A²·s","J","W"},
            [](const Values &v) -> Values {
                const double c = v[1] * 1e-6;
                return {v[0] / v[2], 0.5 * c * v[0] * v[0] / v[2], 0.5 * c * v[0] * v[0], v[0] * v[0] / v[2]};
            }, {}, tr("Vergelijk I²t met de waarde van de zekering of PTC.")},
        {tr("Accuduur"), QStringLiteral("t = C × (1 − rest) / I · E = C × U × η"),
            {{tr("Capaciteit (mAh)"),"2000"},{tr("Belasting (mA)"),"500"},{"U (V)","3.7"},{tr("Rendement (%)"),"85"},{tr("Rest (%)"),"10"}},
            {tr("Looptijd"),tr("Bruikbare lading"),tr("Energie")}, {"h","mAh","Wh"},
            [](const Values &v) -> Values {
                const double usable = v[0] * (1 - v[4] / 100);
                if (usable <= 0)
                    return {};
                return {usable / v[1], usable, usable / 1000 * v[2] * v[3] / 100};
            }, tr("De restlading moet onder 100 % liggen."),
            tr("Bruikbare capaciteit boven de ontlaaddrempel; rendement van de omzetter.")},
        {tr("Wisselvermogen"), QStringLiteral("P = U × I × cosφ · S = U × I · Q = √(S² − P²)\nDriefasen: × √3"),
            {{"U (V)","230"},{"I (A)","10"},{"cosφ","0.8"},{tr("Fasen (1/3)"),"1"}},
            {tr("Werkzaam"),tr("Blind"),tr("Schijnbaar")}, {"W","var","VA"},
            [](const Values &v) -> Values {
                if (v[2] <= 0 || v[2] > 1)
                    return {};
                double factor = 0;
                if (std::abs(v[3] - 1) < 1e-9)
                    factor = 1;
                else if (std::abs(v[3] - 3) < 1e-9)
                    factor = std::sqrt(3.0);
                else
                    return {};
                const double s = v[0] * v[1] * factor;
                const double p = s * v[2];
                return {p, std::sqrt(std::max(0.0, s * s - p * p)), s};
            }, tr("Gebruik cosφ tussen 0 en 1 en 1 of 3 fasen."),
            tr("Enkelfasig of driefasig; Q volgt uit P en S.")},
        {tr("Transformatorrendement"), QStringLiteral("η = Pout / Pin × 100 · Pverlies = Pin − Pout\nRegulatie = (Unl − Ufl) / Ufl × 100"),
            {{"Pin (W)","110"},{"Pout (W)","100"},{"Unl (V)","12"},{"Ufl (V)","11.5"}},
            {tr("Rendement"),tr("Verlies"),tr("Regulatie")}, {"%","W","%"},
            [](const Values &v) -> Values {
                if (v[1] > v[0] || v[2] < v[3])
                    return {};
                return {v[1] / v[0] * 100, v[0] - v[1], (v[2] - v[3]) / v[3] * 100};
            }, tr("Controleer of Pin groter is dan Pout en Unl groter dan Ufl."),
            tr("Nullast- en belastspanning gemeten bij dezelfde ingangsspanning.")},
        {tr("AWG-draad"), QStringLiteral("d = 0,127 × 92^((36 − AWG) / 39) mm\nA = πd² / 4 · R = 0,0175 / A"),
            {{"AWG","20"}},
            {tr("Diameter"),tr("Doorsnede"),tr("Weerstand")}, {"mm","mm²","Ω/m"},
            [](const Values &v) -> Values {
                const double d = 0.127 * std::pow(92.0, (36 - v[0]) / 39);
                const double a = std::acos(-1.) * d * d / 4;
                return {d, a, 0.0175 / a};
            }, {}, tr("Koper bij 20 °C; weerstand in Ω per meter.")},
        {tr("Spoorimpedantie"), QStringLiteral("Zo ≈ 87 / √(εr + 1,41) × ln(5,98H / (0,8W + T))\nεeff ≈ (εr + 1)/2 + (εr − 1)/(2√(1 + 12H/W))"),
            {{"W (mm)","0.3"},{"H (mm)","0.2"},{"T (mm)","0.035"},{"εr","4.6"}},
            {QStringLiteral("Zo"),QStringLiteral("εeff"),tr("Looptijd"),QStringLiteral("L'"),QStringLiteral("C'")},
            {"Ω","×","s/m","H/m","F/m"},
            [](const Values &v) -> Values {
                if (v[3] <= 1)
                    return {};
                const double denominator = 0.8 * v[0] + v[2];
                const double argument = 5.98 * v[1] / denominator;
                if (denominator <= 0 || argument <= 0)
                    return {};
                const double zo = 87 / std::sqrt(v[3] + 1.41) * std::log(argument);
                const double eeff = (v[3] + 1) / 2 + (v[3] - 1) / (2 * std::sqrt(1 + 12 * v[1] / v[0]));
                const double c = 299792458.0;
                const double root = std::sqrt(eeff);
                return {zo, eeff, root / c, zo * root / c, root / (c * zo)};
            }, tr("Gebruik εr > 1 en geldige afmetingen."),
            tr("Microstrip op buitenlaag, IPC-2141A-benadering; quasi-statisch.")},
        {tr("Spoor/smeltstroom"), QStringLiteral("R = 0,0175 × l / (w × t) · ΔU = I × R · P = I² × R\nOnderdonk: Ifuse = A_cmil × √(log10(1 + (Tm − Ta)/(234 + Ta)) / (33 × t_s))"),
            {{"l (mm)","50"},{"w (mm)","1"},{"t (µm)","35"},{"I (A)","2"},{tr("Tijd (s)"),"1"}},
            {tr("Weerstand"),tr("Spanningsval"),tr("Vermogen"),tr("Smeltstroom")}, {"Ω","V","W","A"},
            [](const Values &v) -> Values {
                const double length = v[0] / 1000;
                const double area = v[1] * v[2] * 1e-3;
                const double r = 0.0175 * length / area;
                const double areaMil = (v[1] * 39.3701) * (v[2] * 0.0393701);
                const double areaCmil = areaMil * 4 / std::acos(-1.);
                const double logarithm = std::log10(1 + (1083.0 - 25.0) / (234.0 + 25.0));
                return {r, v[3] * r, v[3] * v[3] * r, areaCmil * std::sqrt(logarithm / (33 * v[4]))};
            }, {}, tr("Onderdonk voor koper: smelt bij 1083 °C, omgeving 25 °C.")},
        {tr("Kristal/CL"), QStringLiteral("C₁ = C₂ = 2 × (CL − Cstray)\nΔf = f × ppm × 10⁻⁶ · fout = f + Δf"),
            {{"f (MHz)","16"},{"ppm","20"},{"CL (pF)","12"},{"Cstray (pF)","3"}},
            {QStringLiteral("C₁ = C₂"),tr("Afwijking"),tr("Frequentie")}, {"F","Hz","Hz"},
            [](const Values &v) -> Values {
                if (v[2] <= v[3])
                    return {};
                const double frequency = v[0] * 1e6;
                const double error = frequency * v[1] * 1e-6;
                return {2 * (v[2] - v[3]) * 1e-12, error, frequency + error};
            }, tr("CL moet groter zijn dan Cstray."),
            tr("Cstray is de strooicapaciteit op de print; ppm is de opgegeven afwijking.")}
    };
}

QList<BenchTool> benchTools()
{
    return {
        {ToolDiagramKind::TPad, {tr("T-verzwakker"), QStringLiteral("K = 10^(A/20) · Rs = Z₀(K−1)/(K+1)\nRp = 2Z₀K/(K²−1)"),
            {{"Z₀ (Ω)", "50"}, {"A (dB)", "6"}},
            {"Rs × 2", "Rp"}, {"Ω", "Ω"},
            [](const Values &v) -> Values {
                const double k = std::pow(10., v[1]/20);
                return {v[0]*(k-1)/(k+1), 2*v[0]*k/(k*k-1)};
            }, {},
            tr("Gelijke bron- en belastingsimpedantie. Rs is de waarde per serieweerstand.")}},
        {ToolDiagramKind::PiPad, {tr("π-verzwakker"), QStringLiteral("K = 10^(A/20) · Rp = Z₀(K+1)/(K−1)\nRs = Z₀(K²−1)/(2K)"),
            {{"Z₀ (Ω)", "50"}, {"A (dB)", "6"}},
            {"Rp × 2", "Rs"}, {"Ω", "Ω"},
            [](const Values &v) -> Values {
                const double k = std::pow(10., v[1]/20);
                return {v[0]*(k+1)/(k-1), v[0]*(k*k-1)/(2*k)};
            }, {},
            tr("Gelijke impedanties. Rp is de waarde per parallelweerstand.")}},
        {ToolDiagramKind::StandingWave, {tr("Reflectie / SWR"), QStringLiteral("ρ = |(RL − Z₀)/(RL + Z₀)|\nSWR = (1 + ρ)/(1 − ρ)"),
            {{"Z₀ (Ω)", "50"}, {"RL (Ω)", "75"}},
            {"|Γ|", "SWR", tr("Gereflecteerd")}, {"×", "×", "%"},
            [](const Values &v) -> Values {
                const double r = std::abs(v[1]-v[0])/(v[1]+v[0]);
                return {r, (1+r)/(1-r), 100*r*r};
            }, {},
            tr("Voor een zuiver ohmse belasting. Het percentage betreft het gereflecteerde vermogen.")}},
        {ToolDiagramKind::RfPower, {tr("RF-vermogen / dBm"), QStringLiteral("dBm = 10 log₁₀(P / 1 mW)\nUrms = √(P R) · Upp = 2√2 Urms"),
            {{"P (mW)", "10"}, {"R (Ω)", "50"}},
            {tr("Vermogensniveau"), "Urms", "Upp"}, {"dBm", "V", "V"},
            [](const Values &v) -> Values {
                const double u = std::sqrt(v[0]*v[1]/1000);
                return {10*std::log10(v[0]), u, 2*std::sqrt(2.)*u};
            }, {},
            tr("Sinusspanning over de opgegeven belasting.")}},
        {ToolDiagramKind::QuarterWave, {tr("λ/4-aanpassing"), QStringLiteral("Zt = √(Z₀ RL) · ℓ = c VF / (4f)"),
            {{"Z₀ (Ω)", "50"}, {"RL (Ω)", "100"}, {"f (MHz)", "100"}, {"VF", "0.66"}},
            {"Zt", "ℓ"}, {"Ω", "m"},
            [](const Values &v) -> Values {
                if (v[3] > 1) return {};
                return {std::sqrt(v[0]*v[1]), 299792458.*v[3]/(4e6*v[2])};
            }, tr("VF mag maximaal 1 zijn."),
            tr("Kwartgolftransformator voor een reële belasting. VF is de verkortingsfactor.")}},
        {ToolDiagramKind::CoaxLine, {tr("Coaxkabel"), QStringLiteral("Z₀ ≈ 60 ln(D/d) / √εr · VF = 1/√εr\nt = ℓ / (c VF)"),
            {{"d (mm)", "1"}, {"D (mm)", "3.5"}, {"εr", "2.25"}, {"ℓ (m)", "10"}},
            {"Z₀", "VF", tr("Looptijd")}, {"Ω", "×", "s"},
            [](const Values &v) -> Values {
                if (v[1] <= v[0] || v[2] < 1) return {};
                const double vf = 1/std::sqrt(v[2]);
                return {60*vf*std::log(v[1]/v[0]), vf, v[3]/(299792458.*vf)};
            }, tr("Kies D groter dan d en εr ≥ 1."),
            tr("d is de diameter van de binnenader en D de binnendiameter van de afscherming.")}},
        {ToolDiagramKind::CapPair, {tr("C-serie/parallel"), QStringLiteral("Cs = C₁C₂ / (C₁ + C₂) · Cp = C₁ + C₂"),
            {{"C₁ (nF)", "100"}, {"C₂ (nF)", "100"}},
            {tr("Serie"), "Parallel"}, {"F", "F"},
            [](const Values &v) -> Values {
                return {1e-9/(1/v[0]+1/v[1]), (v[0]+v[1])*1e-9};
            }, {},
            tr("Twee ideale condensatoren.")}},
        {ToolDiagramKind::CoilPair, {tr("L-serie/parallel"), QStringLiteral("Ls = L₁ + L₂ · Lp = L₁L₂ / (L₁ + L₂)"),
            {{"L₁ (µH)", "100"}, {"L₂ (µH)", "100"}},
            {tr("Serie"), "Parallel"}, {"H", "H"},
            [](const Values &v) -> Values {
                return {(v[0]+v[1])*1e-6, 1e-6/(1/v[0]+1/v[1])};
            }, {},
            tr("Voor spoelen zonder magnetische koppeling.")}},
        {ToolDiagramKind::StarDelta, {tr("Ster naar driehoek"), QStringLiteral("S = RA RB + RB RC + RC RA\nRAB = S / RC · RBC = S / RA · RCA = S / RB"),
            {{"RA (Ω)", "100"}, {"RB (Ω)", "200"}, {"RC (Ω)", "300"}},
            {"RAB", "RBC", "RCA"}, {"Ω", "Ω", "Ω"},
            [](const Values &v) -> Values {
                const double s = v[0]*v[1]+v[1]*v[2]+v[2]*v[0];
                return {s/v[2], s/v[0], s/v[1]};
            }, {},
            tr("De klemmen A, B en C blijven gelijk.")}},
        {ToolDiagramKind::DeltaStar, {tr("Driehoek naar ster"), QStringLiteral("S = RAB + RBC + RCA\nRA = RAB RCA / S · RB = RAB RBC / S · RC = RBC RCA / S"),
            {{"RAB (Ω)", "300"}, {"RBC (Ω)", "300"}, {"RCA (Ω)", "300"}},
            {"RA", "RB", "RC"}, {"Ω", "Ω", "Ω"},
            [](const Values &v) -> Values {
                const double s = v[0]+v[1]+v[2];
                return {v[0]*v[2]/s, v[0]*v[1]/s, v[1]*v[2]/s};
            }, {},
            tr("De klemmen A, B en C blijven gelijk.")}},
        {ToolDiagramKind::Drift, {tr("Weerstandsdrift"), QStringLiteral("δ = tol / 100 + |α ΔT| × 10⁻⁶\nRmin,max = R (1 ± δ)"),
            {{"R (Ω)", "1000"}, {"tol (%)", "1", true}, {"|α| (ppm/K)", "50", true}, {"|ΔT| (K)", "40", true}},
            {"Rmin", "Rmax", "± δ"}, {"Ω", "Ω", "%"},
            [](const Values &v) -> Values {
                const double d = v[1]/100 + v[2]*v[3]*1e-6;
                if (d >= 1) return {};
                return {v[0]*(1-d), v[0]*(1+d), 100*d};
            }, tr("De totale afwijking moet kleiner zijn dan 100%."),
            tr("Maximale afwijking door tolerantie en lineaire temperatuurdrift samen.")}},
        {ToolDiagramKind::Johnson, {tr("Thermische ruis"), QStringLiteral("Un = √(4 k T R B) · Pn = k T B"),
            {{"R (Ω)", "1000"}, {"T (K)", "300"}, {"B (kHz)", "20"}},
            {"Un (RMS)", "Pn"}, {"V", "W"},
            [](const Values &v) -> Values {
                const double p = 1.380649e-23*v[1]*v[2]*1e3;
                return {std::sqrt(4*v[0]*p), p};
            }, {},
            tr("Openklemspanning en beschikbaar ruisvermogen bij aanpassing. B is de ruisbandbreedte.")}},
        {ToolDiagramKind::Enob, {"ADC / ENOB", QStringLiteral("ENOB = (SINAD − 1,76) / 6,02\nSNRideal = 6,02 N + 1,76"),
            {{"SINAD (dB)", "62"}, {"N (bit)", "12"}},
            {"ENOB", "SNR (N)"}, {"bit", "dB"},
            [](const Values &v) -> Values {
                if (v[1] != std::floor(v[1])) return {};
                return {(v[0]-1.76)/6.02, 6.02*v[1]+1.76};
            }, tr("Gebruik een geheel aantal bits."),
            tr("Voor een sinus op volle schaal. N is de nominale ADC-resolutie.")}},
        {ToolDiagramKind::Jitter, {tr("Klokjitter"), QStringLiteral("SNRj = −20 log₁₀(2π f σt)\nσφ = 360° f σt"),
            {{"f (MHz)", "10"}, {"σt (ps)", "10"}},
            {"SNRj", "σφ"}, {"dB", "°"},
            [](const Values &v) -> Values {
                const double j = v[0]*v[1]*1e-6;
                return {-20*std::log10(2*std::acos(-1.)*j), 360*j};
            }, {},
            tr("SNR-limiet voor een sinus bij kleine RMS-tijdfouten.")}},
        {ToolDiagramKind::Aliasing, {tr("Aliasfrequentie"), QStringLiteral("fa = |f − round(f / fs) fs|"),
            {{"f (kHz)", "750"}, {"fs (kS/s)", "1000"}},
            {"Alias", "Nyquist"}, {"Hz", "Hz"},
            [](const Values &v) -> Values {
                return {std::abs(std::remainder(v[0],v[1]))*1000, v[1]*500};
            }, {},
            tr("Eerste Nyquistzone bij reële bemonstering.")}},
        {ToolDiagramKind::Pwm, {tr("PWM-puls"), QStringLiteral("D = D% / 100 · Ton = D / f · Toff = (1 − D) / f\nUgem = D U · Urms = U √D"),
            {{"f (kHz)", "10"}, {"D (%)", "25", true}, {"U (V)", "5"}},
            {"Ton", "Toff", tr("Ugem"), "Urms"}, {"s", "s", "V", "V"},
            [](const Values &v) -> Values {
                const double d = v[1]/100;
                if (d > 1) return {};
                return {d/(v[0]*1000), (1-d)/(v[0]*1000), d*v[2], std::sqrt(d)*v[2]};
            }, tr("D mag maximaal 100% zijn."),
            tr("Ideale pulsen tussen 0 V en U.")}},
        {ToolDiagramKind::Timer, {"Timer / ARR", QStringLiteral("N = round(fclk / (P f)) · ARR = N − 1\nf_out = fclk / (P N)"),
            {{"fclk (MHz)", "16"}, {"P", "8"}, {"f (Hz)", "1000"}},
            {"PSC", "ARR", "f_out", tr("Fout")}, {"counts", "counts", "Hz", "%"},
            [](const Values &v) -> Values {
                const double clock = v[0]*1e6/v[1];
                const double n = std::round(clock/v[2]);
                if (v[1] != std::floor(v[1]) || v[1] > 65536 || n < 1 || n > 65536) return {};
                return {v[1]-1, n-1, clock/n, 100*(clock/n-v[2])/v[2]};
            }, tr("Kies een gehele deler en 1 tot 65536 tellen."),
            tr("16-bit opteller met PSC = P − 1. P is de gehele klokdeler.")}},
        {ToolDiagramKind::Uart, {tr("UART-baudrate"), QStringLiteral("N = round(fclk / (16 baud))\nUBRR = N − 1 · baud′ = fclk / (16 N)"),
            {{"fclk (MHz)", "16"}, {"baud", "9600"}},
            {"UBRR", "baud′", tr("Fout")}, {"counts", "Bd", "%"},
            [](const Values &v) -> Values {
                const double clock = v[0]*1e6/16;
                const double n = std::round(clock/v[1]);
                if (n < 1 || n > 4096) return {};
                return {n-1, clock/n, 100*(clock/n-v[1])/v[1]};
            }, tr("UBRR valt buiten 0–4095."),
            tr("AVR in normale asynchrone modus met 16× oversampling en 12-bit UBRR.")}},
        {ToolDiagramKind::Capture, {tr("Opnameduur"), QStringLiteral("T = N / fs · Δt = 1 / fs"),
            {{"fs (MS/s)", "25"}, {"N", "65536"}},
            {tr("Opnameduur"), "Δt"}, {"s", "s"},
            [](const Values &v) -> Values {
                if (v[1] != std::floor(v[1])) return {};
                return {v[1]/(v[0]*1e6), 1/(v[0]*1e6)};
            }, tr("N moet een geheel getal zijn."),
            tr("N samples per kanaal, zonder dode tijd.")}},
        {ToolDiagramKind::FftBins, {tr("FFT-resolutie"), QStringLiteral("Δf = fs / N · k = round(f / Δf) · fk = k Δf"),
            {{"fs (kS/s)", "1024"}, {"N", "4096"}, {"f (kHz)", "10", true}},
            {"Δf", "k", "fk"}, {"Hz", "counts", "Hz"},
            [](const Values &v) -> Values {
                if (v[1] < 2 || v[1] != std::floor(v[1]) || v[2] > v[0]/2) return {};
                const double step = v[0]*1000/v[1];
                const double bin = std::min(std::floor(v[1]/2),std::round(v[2]*1000/step));
                return {step, bin, bin*step};
            }, tr("Gebruik een gehele N ≥ 2 en f ≤ fs/2."),
            tr("Dichtstbijzijnde FFT-bin zonder nulopvulling. Het venster bepaalt de piekbreedte.")}},
        {ToolDiagramKind::PhaseDelay, {tr("Fase uit tijd"), QStringLiteral("φ = 360° f Δt · T = 1 / f"),
            {{"f (kHz)", "1"}, {"Δt (µs)", "250", true}},
            {"φ", "T"}, {"°", "s"},
            [](const Values &v) -> Values {
                return {0.36*v[0]*v[1], 0.001/v[0]};
            }, {},
            tr("Faseachterstand zonder begrenzing tot één periode.")}},
        {ToolDiagramKind::RlStep, {tr("RL-staprespons"), QStringLiteral("τ = L / R · I(t) = U/R (1 − exp(−t/τ))"),
            {{"R (Ω)", "10"}, {"L (mH)", "10"}, {"U (V)", "5"}, {"t (ms)", "1", true}},
            {"τ", "I(t)", "I∞"}, {"s", "A", "A"},
            [](const Values &v) -> Values {
                const double tau = 1e-3*v[1]/v[0];
                const double i = v[2]/v[0];
                return {tau, -i*std::expm1(-0.001*v[3]/tau), i};
            }, {},
            tr("Spanningsstap bij nul beginstroom. R omvat de wikkelweerstand.")}},
        {ToolDiagramKind::MagneticEnergy, {tr("Spoelenergie"), QStringLiteral("E = ½ L I² · |U| = L |ΔI| / Δt"),
            {{"L (µH)", "100"}, {"I (A)", "2"}, {"Δt (µs)", "10"}},
            {"E", "|U|"}, {"J", "V"},
            [](const Values &v) -> Values {
                return {0.5e-6*v[0]*v[1]*v[1], v[0]*v[1]/v[2]};
            }, {},
            tr("Ideale spoel met lineaire stroomafname van I tot nul in Δt.")}},
        {ToolDiagramKind::Esr, {tr("Condensator-ESR"), QStringLiteral("P = Irms² ESR · Uesr = Irms ESR\n|Z| = √(ESR² + (1 / (2πfC))²)"),
            {{"C (µF)", "100"}, {"ESR (mΩ)", "50"}, {"Irms (A)", "2"}, {"f (kHz)", "100"}},
            {"P", "Uesr", "|Z|"}, {"W", "V", "Ω"},
            [](const Values &v) -> Values {
                const double r = v[1]*1e-3;
                return {v[2]*v[2]*r, v[2]*r, std::hypot(r, 1000/(2*std::acos(-1.)*v[0]*v[3]))};
            }, {},
            tr("Sinusvormige rimpelstroom. De parasitaire inductie is verwaarloosd.")}}
    };
}
} // namespace toolcatalog
