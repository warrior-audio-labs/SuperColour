#include "plugin.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

// Supercolour (Warrior Audio Labs): four-voice supersaw oscillator.
// Conceptual clone of the Acid Rain Technology Ripsaw architecture
// (published specifications): 4 voices x 7 morphing saw-square waves,
// spread detune curves, per-wave hard-sync Shift, stereo spread output
// with soft clipping and voice-count compensation. Original
// implementation; no Acid Rain code, tables, text or branding used.
// Param/input/output enum order = panel creation (tab) order.

static float utSan(float v) { return std::isfinite(v) ? v : 0.f; }
static int utClampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float utClampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float utClamp01(float v) { return utClampf(utSan(v), 0.f, 1.f); }
static float parseFirstFloat(const std::string& s, bool* ok) {
	const char* c = s.c_str();
	while (*c && !((*c >= '0' && *c <= '9') || *c == '-' || *c == '+')) c++;
	if (!*c) { if (ok) *ok = false; return 0.f; }
	char* end = nullptr;
	float v = std::strtof(c, &end);
	if (ok) *ok = end != c && std::isfinite(v);
	return v;
}

struct Supercolour : Module {
	enum ParamId {
		ROOT_PITCH_PARAM, FINE_TUNE_PARAM,
		SHAPE_PARAM, SHAPE_FLICK_PARAM, SHAPE_LOCK_PARAM,
		SPREAD_PARAM, SHIFT_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		IN_POLY_PITCH, IN_POLY_GATE, IN_MASTER_VOCT, IN_MASTER_GATE, IN_SHAPE_CV,
		ENUMS(IN_VOICE, 4),
		IN_SPREAD_CV, IN_SHIFT_CV,
		INPUTS_LEN
	};
	enum OutputId { OUT_L, OUT_R, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	int routingMode = 0; // 0 Distribute, 1 Broadcast
	bool shapeLocked = false;
	float lockedMorph = 0.f;
	dsp::SchmittTrigger lockTrig;

	struct RootPitchQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			static const char* names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
			int total = 36 + utClampi((int) std::round(getValue()), -24, 48);
			return string::f("%s%d", names[utClampi(total % 12, 0, 11)], total / 12 - 1);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(utClampf(v, -24.f, 48.f));
		}
	};
	struct CentsQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			return string::f("%+d cents", (int) std::round(getValue()));
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(utClampf(v, getMinValue(), getMaxValue()));
		}
	};
	struct ShiftQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<Supercolour*>(module);
			int semi = m ? m->effShiftSemi() : (int) std::round(getValue());
			return string::f("%+d semitones", semi);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(utClampf(v, 0.f, 24.f));
		}
	};

	Supercolour() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam<RootPitchQuantity>(ROOT_PITCH_PARAM, -24.f, 48.f, 0.f, "Root Pitch");
		getParamQuantity(ROOT_PITCH_PARAM)->snapEnabled = true;
		configParam<CentsQuantity>(FINE_TUNE_PARAM, -50.f, 50.f, 0.f, "Fine Tune", " cents");
		configParam(SHAPE_PARAM, 0.f, 1.f, 0.f, "Shape Morph", " %", 0.f, 100.f);
		configSwitch(SHAPE_FLICK_PARAM, 0.f, 1.f, 0.f, "Shape Flick", {"Saw", "Square"});
		configSwitch(SHAPE_LOCK_PARAM, 0.f, 1.f, 0.f, "Shape Lock", {"Off", "On"});
		configParam(SPREAD_PARAM, 0.f, 1.f, 0.5f, "Spread", " %", 0.f, 100.f);
		configParam<ShiftQuantity>(SHIFT_PARAM, 0.f, 24.f, 0.f, "Shift Sync", " semitones");
		getParamQuantity(SHIFT_PARAM)->snapEnabled = true;

		configInput(IN_POLY_PITCH, "Poly Pitch Input");
		configInput(IN_POLY_GATE, "Poly Gate Input");
		configInput(IN_MASTER_VOCT, "Master V/Oct Input");
		configInput(IN_MASTER_GATE, "Master Gate Input");
		configInput(IN_SHAPE_CV, "Shape CV Input");
		for (int i = 0; i < 4; i++)
			configInput(IN_VOICE + i, string::f("Voice %d Pitch Input", i + 1));
		configInput(IN_SPREAD_CV, "Spread CV Input");
		configInput(IN_SHIFT_CV, "Shift CV Input");
		configOutput(OUT_L, "Output Left");
		configOutput(OUT_R, "Output Right");
	}

	float paramVal(int pid) { return utSan(params[pid].getValue()); }
	bool connected(int iid) { return inputs[iid].isConnected(); }
	float inVolts(int iid, int ch) {
		if (!connected(iid)) return 0.f;
		int n = std::max(1, inputs[iid].getChannels());
		return utSan(inputs[iid].getVoltage(std::min(ch, n - 1)));
	}
	int polyCh(int iid) { return connected(iid) ? std::max(0, inputs[iid].getChannels()) : 0; }

	int effShiftSemi() {
		int semi = (int) std::round(paramVal(SHIFT_PARAM));
		if (connected(IN_SHIFT_CV))
			semi += (int) std::round(utClampf(inputs[IN_SHIFT_CV].getVoltage(), -5.f, 5.f) * 2.4f);
		return utClampi(semi, 0, 36);
	}
	float effSpread() {
		float v = paramVal(SPREAD_PARAM);
		if (connected(IN_SPREAD_CV))
			v += utClampf(inputs[IN_SPREAD_CV].getVoltage(), -5.f, 5.f) / 10.f;
		return utClamp01(v);
	}
	float effShapeKnob() {
		float v = paramVal(SHAPE_PARAM);
		if (connected(IN_SHAPE_CV))
			v += utClampf(inputs[IN_SHAPE_CV].getVoltage(), -5.f, 5.f) / 10.f;
		return utClamp01(v);
	}
	float effMorph() {
		if (paramVal(SHAPE_LOCK_PARAM) > 0.5f) return lockedMorph;
		float k = effShapeKnob();
		return paramVal(SHAPE_FLICK_PARAM) > 0.5f ? 1.f - k : k;
	}

	// Harmonic-additive wave: morph between saw (1/h all) and square (1/h odd).
	// Chebyshev recurrence from the fundamental sine/cosine (no per-harmonic sin calls).
	static float harmonicWave(double phase, float morph, int maxHarm) {
		double p = phase - std::floor(phase);
		double theta = p * 2.0 * 3.14159265358979;
		double s1 = std::sin(theta);
		double c1 = std::cos(theta);
		double sum = 0.0;
		double norm = 0.0;
		double sinPrev = 0.0; // sin(0*theta)
		double sinCur = s1;   // sin(1*theta)
		for (int h = 1; h <= maxHarm; h++) {
			double amp;
			if (h % 2 == 1) {
				amp = (1.0 - morph) * (1.0 / h) + morph * (1.0 / h);
			} else {
				amp = (1.0 - morph) * (1.0 / h);
			}
			sum += amp * sinCur;
			norm += amp;
			double sinNext = 2.0 * c1 * sinCur - sinPrev;
			sinPrev = sinCur;
			sinCur = sinNext;
		}
		if (norm <= 0.0) return 0.f;
		return (float) (sum / norm);
	}

	struct WaveState {
		double phase = 0.0;
		double slavePhase = 0.0;
	};
	WaveState waves[4][16][7]; // [voice][channel][wave]

	void process(const ProcessArgs& args) override {
		float sr = args.sampleRate;

		// Shape lock capture on rising edge.
		bool lockOn = paramVal(SHAPE_LOCK_PARAM) > 0.5f;
		bool lockEdge = lockTrig.process(lockOn ? 1.f : 0.f);
		if (lockOn && (lockEdge || !shapeLocked)) {
			float k = effShapeKnob();
			lockedMorph = paramVal(SHAPE_FLICK_PARAM) > 0.5f ? 1.f - k : k;
		}
		shapeLocked = lockOn;
		float morph = effMorph();
		float spread = effSpread();
		int shiftSemi = effShiftSemi();
		float shiftRatio = std::pow(2.f, (float) shiftSemi / 12.f);
		float rootSemi = paramVal(ROOT_PITCH_PARAM) + (36.f + paramVal(FINE_TUNE_PARAM) / 100.f - 36.f);
		float rootSemiTotal = 36.f + paramVal(ROOT_PITCH_PARAM) + paramVal(FINE_TUNE_PARAM) / 100.f;
		(void) rootSemi;

		int polyPitchCh = polyCh(IN_POLY_PITCH);
		int polyGateCh = polyCh(IN_POLY_GATE);
		int masterGateCh = polyCh(IN_MASTER_GATE);
		bool anyPolyPatched = connected(IN_POLY_PITCH) || connected(IN_POLY_GATE);
		bool anyMonoPatched = false;
		for (int i = 0; i < 4; i++) if (connected(IN_VOICE + i)) anyMonoPatched = true;
		bool nothingPatched = !anyPolyPatched && !anyMonoPatched && !connected(IN_MASTER_VOCT) && !connected(IN_MASTER_GATE);

		float mixL = 0.f, mixR = 0.f;
		int activeWaves = 0;

		// Detune offsets (cents) per wave index -3..+3, nonlinear in Spread.
		static const float wavePos[7] = {-1.f, -0.66f, -0.33f, 0.f, 0.33f, 0.66f, 1.f};
		float spreadCurve = std::pow(spread, 1.4f) * 160.f; // max offset cents at spread=1

		for (int v = 0; v < 4; v++) {
			// Determine this voice's channel list: {globalCh, localCh}
			struct ChMap { int globalCh; int localCh; };
			std::vector<ChMap> chans;
			bool monoOverride = connected(IN_VOICE + v);
			if (monoOverride) {
				chans.push_back({0, 0});
			} else if (routingMode == 1) { // Broadcast
				int n = std::max(polyPitchCh, polyGateCh);
				for (int g = 0; g < n && g < 16; g++) chans.push_back({g, g});
				if (chans.empty() && nothingPatched && v == 0) chans.push_back({0, 0});
			} else { // Distribute
				int n = std::max(polyPitchCh, polyGateCh);
				if (v < n) chans.push_back({v, 0});
				else if (nothingPatched && v == 0) chans.push_back({0, 0});
			}
			if (chans.empty()) continue;

			for (auto& cm : chans) {
				int gch = cm.globalCh;
				int lch = cm.localCh;
				float voct = 0.f;
				bool active = false;
				if (monoOverride) {
					voct = inVolts(IN_VOICE + v, 0);
					active = true;
				} else {
					if (gch < polyPitchCh) { voct = inVolts(IN_POLY_PITCH, gch); active = true; }
					if (gch < polyGateCh) active = true;
					if (nothingPatched && v == 0) { voct = 0.f; active = true; }
				}
				// Poly gate, when patched, gates activation per channel.
				if (!monoOverride && polyGateCh > 0 && gch < polyGateCh) {
					active = inVolts(IN_POLY_GATE, gch) >= 1.f;
				}
				// Master gate ORs activation.
				bool masterGate = false;
				if (masterGateCh > 0) masterGate = inVolts(IN_MASTER_GATE, std::min(gch, masterGateCh - 1)) >= 1.f;
				else if (connected(IN_MASTER_GATE)) masterGate = inputs[IN_MASTER_GATE].getVoltage() >= 1.f;
				if (masterGate) active = true;
				if (!active && !(nothingPatched && v == 0)) continue;

				float mVoct = polyCh(IN_MASTER_VOCT) > 0 ? inVolts(IN_MASTER_VOCT, std::min(gch, std::max(0, polyCh(IN_MASTER_VOCT) - 1))) : 0.f;
				float semisTotal = rootSemiTotal + voct * 12.f + mVoct * 12.f;
				// Clamp to C0-C7 span (MIDI 12..96 in 1V/oct terms below).
				// semisTotal is an absolute MIDI-style note number (C2 = 36, A4 = 69).
				float freqBase = 440.f * std::pow(2.f, (semisTotal - 69.f) / 12.f);
				freqBase = utClampf(freqBase, 16.35f, 2093.f);

				for (int w = 0; w < 7; w++) {
					float detuneCents = wavePos[w] * spreadCurve;
					float freq = freqBase * std::pow(2.f, detuneCents / 1200.f);
					WaveState& ws = waves[v][lch][w];
					double prevPhase = ws.phase;
					ws.phase += (double) (freq / sr);
					bool wrapped = std::floor(ws.phase) > std::floor(prevPhase);
					if (ws.phase >= 1.0) ws.phase -= std::floor(ws.phase);
					float slaveFreq = freq * shiftRatio;
					ws.slavePhase += (double) (slaveFreq / sr);
					if (wrapped) ws.slavePhase = 0.0; // hard sync reset (also keeps 0-shift slave == master)
					if (ws.slavePhase >= 1.0) ws.slavePhase -= std::floor(ws.slavePhase);

					int maxHarm = (int) std::floor(sr * 0.5 / std::max(1.f, slaveFreq));
					maxHarm = utClampi(maxHarm, 1, 32);
					float s = harmonicWave(ws.slavePhase, morph, maxHarm);

					float pan = wavePos[w]; // -1..+1 across the 7 waves
					float ang = (pan + 1.f) * 3.14159265f / 4.f;
					float gl = std::cos(ang);
					float gr = std::sin(ang);
					mixL += s * gl;
					mixR += s * gr;
					activeWaves++;
				}
			}
		}

		float comp = activeWaves > 0 ? 1.f / std::sqrt((float) activeWaves) : 0.f;
		float outL = std::tanh(mixL * comp * 1.8f) * 5.f;
		float outR = std::tanh(mixR * comp * 1.8f) * 5.f;
		bool onlyL = outputs[OUT_L].isConnected() && !outputs[OUT_R].isConnected();
		bool onlyR = outputs[OUT_R].isConnected() && !outputs[OUT_L].isConnected();
		if (onlyL || onlyR) {
			float mono = utClampf((outL + outR) * 0.5f, -10.f, 10.f);
			outputs[OUT_L].setVoltage(mono);
			outputs[OUT_R].setVoltage(mono);
		} else {
			outputs[OUT_L].setVoltage(utClampf(outL, -10.f, 10.f));
			outputs[OUT_R].setVoltage(utClampf(outR, -10.f, 10.f));
		}
	}

	void onReset() override {
		Module::onReset();
		for (int v = 0; v < 4; v++)
			for (int c = 0; c < 16; c++)
				for (int w = 0; w < 7; w++) waves[v][c][w] = WaveState();
		routingMode = 0;
		shapeLocked = false;
		lockedMorph = 0.f;
		lockTrig.reset();
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "formatVersion", json_integer(1));
		json_object_set_new(rootJ, "routingMode", json_integer(routingMode));
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		if (!rootJ) return;
		json_t* rm = json_object_get(rootJ, "routingMode");
		if (rm && json_is_integer(rm)) routingMode = utClampi((int) json_integer_value(rm), 0, 1);
	}
};

struct SupercolourWidget : ModuleWidget {
	SupercolourWidget(Supercolour* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Supercolour.svg")));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Row 1: root pitch + fine
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(45.f, 40.f), module, Supercolour::ROOT_PITCH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(120.f, 40.f), module, Supercolour::FINE_TUNE_PARAM));
		// Row 2: shape cluster
		addParam(createParamCentered<RoundBlackKnob>(Vec(195.f, 88.f), module, Supercolour::SHAPE_PARAM));
		addParam(createParamCentered<CKSS>(Vec(270.f, 88.f), module, Supercolour::SHAPE_FLICK_PARAM));
		addParam(createParamCentered<CKSS>(Vec(345.f, 88.f), module, Supercolour::SHAPE_LOCK_PARAM));

		// Row 3: spread + shift
		addParam(createParamCentered<RoundBlackKnob>(Vec(60.f, 140.f), module, Supercolour::SPREAD_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(150.f, 140.f), module, Supercolour::SHIFT_PARAM));

		// Jacks row 1: poly + master inputs
		addInput(createInputCentered<PJ301MPort>(Vec(45.f, 196.f), module, Supercolour::IN_POLY_PITCH));
		addInput(createInputCentered<PJ301MPort>(Vec(120.f, 196.f), module, Supercolour::IN_POLY_GATE));
		addInput(createInputCentered<PJ301MPort>(Vec(195.f, 196.f), module, Supercolour::IN_MASTER_VOCT));
		addInput(createInputCentered<PJ301MPort>(Vec(270.f, 196.f), module, Supercolour::IN_MASTER_GATE));
		addInput(createInputCentered<PJ301MPort>(Vec(345.f, 196.f), module, Supercolour::IN_SHAPE_CV));

		// Jacks row 2: per-voice mono pitch + remaining CVs
		addInput(createInputCentered<PJ301MPort>(Vec(45.f, 244.f), module, Supercolour::IN_VOICE + 0));
		addInput(createInputCentered<PJ301MPort>(Vec(120.f, 244.f), module, Supercolour::IN_VOICE + 1));
		addInput(createInputCentered<PJ301MPort>(Vec(195.f, 244.f), module, Supercolour::IN_VOICE + 2));
		addInput(createInputCentered<PJ301MPort>(Vec(270.f, 244.f), module, Supercolour::IN_VOICE + 3));
		addInput(createInputCentered<PJ301MPort>(Vec(345.f, 244.f), module, Supercolour::IN_SPREAD_CV));
		addInput(createInputCentered<PJ301MPort>(Vec(395.f, 244.f), module, Supercolour::IN_SHIFT_CV));

		// Outputs row
		addOutput(createOutputCentered<PJ301MPort>(Vec(60.f, 320.f), module, Supercolour::OUT_L));
		addOutput(createOutputCentered<PJ301MPort>(Vec(150.f, 320.f), module, Supercolour::OUT_R));
	}

	void appendContextMenu(Menu* menu) override {
		auto* m = dynamic_cast<Supercolour*>(module);
		if (!m) return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Poly routing mode", m->routingMode == 1 ? "Broadcast" : "Distribute", [=](Menu* sub) {
			sub->addChild(createMenuItem("Distribute (ch 1-4 to Voices 1-4)", m->routingMode == 0 ? "On" : "", [=]() { m->routingMode = 0; }));
			sub->addChild(createMenuItem("Broadcast (all channels to all voices)", m->routingMode == 1 ? "On" : "", [=]() { m->routingMode = 1; }));
		}));
	}
};

Model* modelSuperColour = createModel<Supercolour, SupercolourWidget>("SuperColour");
