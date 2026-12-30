/*
 * RanDi (Random Distributor) - trigger distributor for the Expert Sleepers disting NT
 * One trigger in, spread over 2-8 busses: ordered, shuffled, random or looped.
 *
 * Copyright (C) 2026 xof
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. It is distributed WITHOUT ANY WARRANTY.
 * See <https://www.gnu.org/licenses/>.
 *
 * Built with the disting NT API (MIT, (c) 2025 Expert Sleepers Ltd).
 */

#include <cstddef>
#include <distingnt/api.h>
#include <distingnt/serialisation.h>
#include <new>

enum { kMaxOuts = 8, kMaxLoop = 32, kHistory = 32, kNone = 255 };

enum Mode { kForward, kReverse, kPingPong, kShuffle, kWalk, kRandom, kLoop, kNumModes };

enum
{
	kPMode, kPRepeat, kPMaxRepeat, kPRandom, kPDensity, kPDouble,
	kPLoopLength, kPNewLoop,
	kPGateLength, kPLevel, kPLevelVary,
	kPTrigger, kPReset,
	kNumFixed,						// then: N weights, N x (output bus, output mode)
	kMaxParams = kNumFixed + 3 * kMaxOuts
};

static const char* const modeNames[] = { "Forward", "Reverse", "Ping-pong", "Shuffle", "Walk", "Random", "Loop", NULL };
static const char* const offOn[] = { "Off", "On", NULL };

static const char* const weightNames[kMaxOuts] = {
	"Weight 1", "Weight 2", "Weight 3", "Weight 4", "Weight 5", "Weight 6", "Weight 7", "Weight 8" };
static const char* const outNames[kMaxOuts] = {
	"Output 1", "Output 2", "Output 3", "Output 4", "Output 5", "Output 6", "Output 7", "Output 8" };
static const char* const outModeNames[kMaxOuts] = {
	"Output 1 mode", "Output 2 mode", "Output 3 mode", "Output 4 mode",
	"Output 5 mode", "Output 6 mode", "Output 7 mode", "Output 8 mode" };

static const _NT_parameter fixedParams[kNumFixed] = {
	{ "Mode",         0, kNumModes - 1, kShuffle, kNT_unitEnum, 0, modeNames },
	{ "Repeat",       0, 100, 0,   kNT_unitPercent, 0, NULL },
	{ "Max in a row", 1, 16,  3,   kNT_unitNone,    0, NULL },
	{ "Random",       0, 100, 0,   kNT_unitPercent, 0, NULL },
	{ "Density",      0, 100, 100, kNT_unitPercent, 0, NULL },
	{ "Double",       0, 100, 0,   kNT_unitPercent, 0, NULL },
	{ "Loop length",  1, kMaxLoop, 16, kNT_unitNone, 0, NULL },
	{ "New loop",     0, 1,   0,   kNT_unitEnum,    0, offOn },
	{ "Gate length",  0, 200, 10,  kNT_unitHasStrings, 0, NULL },
	{ "Level",        15, 100, 50, kNT_unitVolts,   kNT_scaling10, NULL },
	{ "Level vary",   0, 100, 0,   kNT_unitPercent, 0, NULL },
	NT_PARAMETER_CV_INPUT( "Trigger input", 1, 3 )
	NT_PARAMETER_CV_INPUT( "Reset input", 0, 0 )
};

static const uint8_t pageDistribute[] = { kPMode, kPRepeat, kPRandom, kPMaxRepeat, kPDensity, kPDouble };
static const uint8_t pageLoop[]       = { kPLoopLength, kPNewLoop, kPRandom };
static const uint8_t pageGate[]       = { kPGateLength, kPLevel, kPLevelVary };

static const _NT_specification specs[] = {
	{ "Outputs", 2, kMaxOuts, 6, kNT_typeGeneric },
};

struct RanDi : public _NT_algorithm
{
	int				numOuts;
	_NT_parameter	params[kMaxParams];
	uint8_t			pageWeights[kMaxOuts];
	uint8_t			pageRouting[2 + 2 * kMaxOuts];
	_NT_parameterPage pageDefs[5];
	_NT_parameterPages pagesDef;

	// sequencing
	uint32_t		rng;
	uint8_t			last;			// pad played last, kNone after reset
	uint8_t			inARow;			// how often it has played in a row
	int8_t			dir;			// ping-pong direction
	uint8_t			bag;			// shuffle: pads still to come in this round
	uint8_t			loopPos;		// loop: step that plays next
	uint8_t			loop[kMaxLoop];
	bool			loopValid;
	int8_t			lastNewLoop;	// -1 until the first step()

	// edges and gates
	bool			trigHigh, resetHigh;
	struct Gate { int remaining; int gap; float level; bool follow; } gates[kMaxOuts];

	// display
	uint8_t			history[kHistory];
	uint8_t			historyPos;
	int				flash[kMaxOuts];

	int weight( int i ) const { return v[kNumFixed + i]; }
	int outBus( int i ) const { return v[kNumFixed + numOuts + 2 * i]; }
	bool replace( int i ) const { return v[kNumFixed + numOuts + 2 * i + 1] != 0; }

	uint32_t rand()
	{
		rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
		return rng;
	}
	int below( int n ) { return (int)( ( (uint64_t)rand() * (uint32_t)n ) >> 32 ); }
	bool chance( int percent ) { return below( 100 ) < percent; }

	// Pads with a weight of 0 are out of the game in every mode.
	uint8_t enabledMask() const
	{
		uint8_t m = 0;
		for ( int i = 0; i < numOuts; ++i )
			if ( weight( i ) > 0 )
				m |= 1 << i;
		return m;
	}

	// Weighted random pick from mask; kNone if the mask is empty.
	uint8_t pick( uint8_t mask )
	{
		int total = 0;
		for ( int i = 0; i < numOuts; ++i )
			if ( mask & ( 1 << i ) )
				total += weight( i );
		if ( total <= 0 )
			return kNone;
		int r = below( total );
		for ( int i = 0; i < numOuts; ++i )
			if ( mask & ( 1 << i ) )
			{
				r -= weight( i );
				if ( r < 0 )
					return i;
			}
		return kNone;
	}

	// Same, but avoids one or two pads as long as anything else is left.
	uint8_t pickAvoiding( uint8_t mask, uint8_t a, uint8_t b = kNone )
	{
		uint8_t m = mask;
		if ( a < 8 && ( m & ~( 1 << a ) ) )
			m &= ~( 1 << a );
		if ( b < 8 && ( m & ~( 1 << b ) ) )
			m &= ~( 1 << b );
		return pick( m );
	}

	// Next enabled pad from 'from' in direction d, going round at the ends.
	uint8_t neighbour( uint8_t mask, int from, int d ) const
	{
		for ( int k = 1; k <= numOuts; ++k )
		{
			int i = ( from + d * k + 2 * numOuts ) % numOuts;
			if ( mask & ( 1 << i ) )
				return i;
		}
		return kNone;
	}

	void makeLoop( uint8_t mask )
	{
		for ( int i = 0; i < kMaxLoop; ++i )
		{
			uint8_t p = pickAvoiding( mask, i ? loop[i - 1] : (uint8_t)kNone );
			loop[i] = p == kNone ? 0 : p;
		}
		loopValid = true;
	}

	void reset()
	{
		last = kNone;
		inARow = 0;
		dir = 1;
		bag = 0;
		loopPos = 0;
	}

	uint8_t next( uint8_t mask )
	{
		const int mode = v[kPMode];
		const bool canRepeat = last < numOuts && ( mask & ( 1 << last ) ) && inARow < v[kPMaxRepeat];
		const bool repeat = canRepeat && chance( v[kPRepeat] );

		if ( mode == kLoop )
		{
			// The loop always moves on, so it stays in step with the bar.
			const int len = v[kPLoopLength];
			if ( loopPos >= len )
				loopPos = 0;
			const int pos = loopPos;
			loopPos = ( pos + 1 ) % len;
			if ( chance( v[kPRandom] ) )
			{
				uint8_t p = pickAvoiding( mask, loop[( pos + len - 1 ) % len], loop[( pos + 1 ) % len] );
				if ( p != kNone )
					loop[pos] = p;
			}
			if ( repeat )
				return last;
			uint8_t p = loop[pos];
			if ( p >= numOuts || !( mask & ( 1 << p ) ) )
				p = neighbour( mask, p % numOuts, 1 );
			return p;
		}

		if ( repeat )
			return last;

		uint8_t p = kNone;
		if ( mode == kRandom || chance( v[kPRandom] ) )
			p = pickAvoiding( mask, last );		// a jump; ordered modes carry on from there
		else switch ( mode )
		{
		case kForward:
			p = neighbour( mask, last < numOuts ? last : numOuts - 1, 1 );
			break;
		case kReverse:
			p = neighbour( mask, last < numOuts ? last : 0, -1 );
			break;
		case kPingPong:
			if ( last >= numOuts )
				p = neighbour( mask, numOuts - 1, 1 );
			else
			{
				p = neighbour( mask, last, dir );
				if ( ( dir > 0 && p <= last ) || ( dir < 0 && p >= last ) )
				{
					dir = -dir;
					p = neighbour( mask, last, dir );
				}
			}
			break;
		case kWalk:
			p = last < numOuts ? neighbour( mask, last, ( rand() >> 31 ) ? 1 : -1 ) : pick( mask );
			break;
		default:	// kShuffle
			bag &= mask;
			if ( !bag )
				bag = mask;
			p = pickAvoiding( bag, last );
			break;
		}
		if ( p < 8 )
		{
			bag &= ~( 1 << p );
		}
		return p;
	}

	void fire( int i )
	{
		Gate& g = gates[i];
		const int ms = v[kPGateLength];
		const int sr = NT_globals.sampleRate;
		// A gate that is still up needs a short gap, or the next hit has no edge.
		g.gap = g.remaining > 0 ? sr / 1000 : 0;
		g.follow = ms == 0;
		g.remaining = ms == 0 ? 1 : ms * sr / 1000;
		float level = v[kPLevel] * 0.1f;
		level *= 1.0f - v[kPLevelVary] * 0.01f * ( below( 1001 ) * 0.001f );
		g.level = level < 1.5f ? 1.5f : level;	// stay clear of the usual 1 V threshold
		flash[i] = sr / 8;
	}

	void trigger()
	{
		const uint8_t mask = enabledMask();
		if ( !mask )
			return;
		if ( !loopValid )
			makeLoop( mask );
		if ( !chance( v[kPDensity] ) )
		{
			if ( v[kPMode] == kLoop )
				loopPos = ( loopPos + 1 ) % v[kPLoopLength];
			history[historyPos] = 0;
			historyPos = ( historyPos + 1 ) % kHistory;
			return;
		}
		const uint8_t p = next( mask );
		if ( p >= numOuts )
			return;
		if ( p == last )
		{
			if ( inARow < 255 )
				++inARow;
		}
		else
			inARow = 1;
		last = p;
		uint8_t hit = 1 << p;
		fire( p );
		if ( chance( v[kPDouble] ) )
		{
			const uint8_t q = pick( mask & ~hit );
			if ( q < numOuts )
			{
				fire( q );
				hit |= 1 << q;
			}
		}
		history[historyPos] = hit;
		historyPos = ( historyPos + 1 ) % kHistory;
	}
};

static void calculateRequirements( _NT_algorithmRequirements& req, const int32_t* specifications )
{
	req.numParameters = kNumFixed + 3 * specifications[0];
	req.sram = sizeof(RanDi);
	req.dram = 0;
	req.dtc = 0;
	req.itc = 0;
}

static _NT_algorithm* construct( const _NT_algorithmMemoryPtrs& ptrs, const _NT_algorithmRequirements&, const int32_t* specifications )
{
	RanDi* a = new ( ptrs.sram ) RanDi();
	const int n = a->numOuts = specifications[0];

	for ( int i = 0; i < kNumFixed; ++i )
		a->params[i] = fixedParams[i];
	a->pageRouting[0] = kPTrigger;
	a->pageRouting[1] = kPReset;
	for ( int i = 0; i < n; ++i )
	{
		const int w = kNumFixed + i;
		const int o = kNumFixed + n + 2 * i;
		const int16_t bus = kNT_numInputBusses + kNT_numOutputBusses + 1 + i;	// Aux 1...
		a->params[w]     = { weightNames[i], 0, 100, 50, kNT_unitPercent, 0, NULL };
		a->params[o]     = { outNames[i], 0, kNT_lastBus, bus, kNT_unitCvOutput, 0, NULL };
		a->params[o + 1] = { outModeNames[i], 0, 1, 0, kNT_unitOutputMode, 0, NULL };
		a->pageWeights[i] = w;
		a->pageRouting[2 + 2 * i] = o;
		a->pageRouting[3 + 2 * i] = o + 1;
	}
	a->pageDefs[0] = { "Distribute", ARRAY_SIZE(pageDistribute), 0, { 0, 0 }, pageDistribute };
	a->pageDefs[1] = { "Loop", ARRAY_SIZE(pageLoop), 0, { 0, 0 }, pageLoop };
	a->pageDefs[2] = { "Weights", (uint8_t)n, 0, { 0, 0 }, a->pageWeights };
	a->pageDefs[3] = { "Gates", ARRAY_SIZE(pageGate), 0, { 0, 0 }, pageGate };
	a->pageDefs[4] = { "Routing", (uint8_t)( 2 + 2 * n ), 0, { 0, 0 }, a->pageRouting };
	a->pagesDef.numPages = ARRAY_SIZE(a->pageDefs);
	a->pagesDef.pages = a->pageDefs;
	a->parameters = a->params;
	a->parameterPages = &a->pagesDef;

	a->rng = NT_getCpuCycleCount() * 2654435761u ^ (uint32_t)(uintptr_t)a;
	if ( !a->rng )
		a->rng = 0x9E3779B9u;
	for ( int i = 0; i < 8; ++i )
		a->rand();
	a->lastNewLoop = -1;
	a->reset();
	return a;
}

static void step( _NT_algorithm* self, float* busFrames, int numFramesBy4 )
{
	RanDi* a = (RanDi*)self;
	const int numFrames = numFramesBy4 * 4;
	const int n = a->numOuts;
	const float* trig = busFrames + ( a->v[kPTrigger] - 1 ) * numFrames;
	const float* rst = a->v[kPReset] ? busFrames + ( a->v[kPReset] - 1 ) * numFrames : NULL;

	float* out[kMaxOuts];
	bool replace[kMaxOuts];
	for ( int i = 0; i < n; ++i )
	{
		const int bus = a->outBus( i );
		out[i] = bus ? busFrames + ( bus - 1 ) * numFrames : NULL;
		replace[i] = a->replace( i );
		a->flash[i] = a->flash[i] > numFrames ? a->flash[i] - numFrames : 0;
	}

	// "New loop" acts when it goes from Off to On, not when a preset loads as On.
	const int newLoop = a->v[kPNewLoop];
	if ( newLoop && a->lastNewLoop == 0 )
		a->loopValid = false;		// made afresh on the next trigger
	a->lastNewLoop = newLoop;

	for ( int s = 0; s < numFrames; ++s )
	{
		const float t = trig[s];	// read first: an output may share the bus
		if ( rst )
		{
			const float r = rst[s];
			if ( !a->resetHigh && r > 1.0f )
			{
				a->resetHigh = true;
				a->reset();
			}
			else if ( r < 0.5f )
				a->resetHigh = false;
		}
		if ( !a->trigHigh && t > 1.0f )
		{
			a->trigHigh = true;
			a->trigger();
		}
		else if ( t < 0.5f )
			a->trigHigh = false;

		for ( int i = 0; i < n; ++i )
		{
			RanDi::Gate& g = a->gates[i];
			float x = 0.0f;
			if ( g.remaining > 0 )
			{
				if ( g.gap > 0 )
					--g.gap;
				else if ( g.follow )
				{
					if ( a->trigHigh )
						x = g.level;
					else
						g.remaining = 0;
				}
				else
				{
					x = g.level;
					--g.remaining;
				}
			}
			if ( out[i] )
			{
				if ( replace[i] )
					out[i][s] = x;
				else
					out[i][s] += x;
			}
		}
	}
}

static int parameterString( _NT_algorithm*, int p, int v, char* buff )
{
	if ( p != kPGateLength )
		return 0;
	if ( v == 0 )
	{
		const char* s = "As input";
		int i = 0;
		for ( ; s[i]; ++i )
			buff[i] = s[i];
		buff[i] = 0;
		return i;
	}
	int len = NT_intToString( buff, v );
	buff[len++] = ' ';
	buff[len++] = 'm';
	buff[len++] = 's';
	buff[len] = 0;
	return len;
}

static bool draw( _NT_algorithm* self )
{
	RanDi* a = (RanDi*)self;
	const int n = a->numOuts;
	const int w = 256 / n;
	for ( int i = 0; i < n; ++i )
	{
		const int x0 = i * w + 1, x1 = ( i + 1 ) * w - 3;
		const bool on = a->flash[i] > 0;
		const bool enabled = a->weight( i ) > 0;
		NT_drawShapeI( on ? kNT_rectangle : kNT_box, x0, 22, x1, 40, on ? 15 : enabled ? 6 : 2 );
		char buff[2] = { (char)( '1' + i ), 0 };
		NT_drawText( ( x0 + x1 ) / 2, 35, buff, on ? 0 : enabled ? 15 : 4, kNT_textCentre );
	}
	// The last 32 triggers, newest on the right, one row per pad.
	for ( int h = 0; h < kHistory; ++h )
	{
		const uint8_t hit = a->history[( a->historyPos + h ) % kHistory];
		for ( int i = 0; i < n; ++i )
			if ( hit & ( 1 << i ) )
				NT_drawShapeI( kNT_rectangle, h * 8 + 1, 46 + 2 * i, h * 8 + 6, 47 + 2 * i, 4 + h / 3 );
	}
	return false;
}

static void serialise( _NT_algorithm* self, _NT_jsonStream& stream )
{
	RanDi* a = (RanDi*)self;
	if ( !a->loopValid )
		return;
	stream.addMemberName( "loop" );
	stream.openArray();
	for ( int i = 0; i < kMaxLoop; ++i )
		stream.addNumber( (int)a->loop[i] );
	stream.closeArray();
}

static bool deserialise( _NT_algorithm* self, _NT_jsonParse& parse )
{
	RanDi* a = (RanDi*)self;
	int members;
	if ( !parse.numberOfObjectMembers( members ) )
		return false;
	for ( int m = 0; m < members; ++m )
	{
		if ( parse.matchName( "loop" ) )
		{
			int num;
			if ( !parse.numberOfArrayElements( num ) )
				return false;
			for ( int i = 0; i < num; ++i )
			{
				int x;
				if ( !parse.number( x ) )
					return false;
				if ( i < kMaxLoop )
					a->loop[i] = x >= 0 && x < kMaxOuts ? x : 0;
			}
			a->loopValid = num >= kMaxLoop;
		}
		else if ( !parse.skipMember() )
			return false;
	}
	return true;
}

static const _NT_factory factory = {
	.guid = NT_MULTICHAR( 'X', 'f', 'G', 'm' ),
	.name = "RanDi",
	.description = "Random Distributor: one trigger to 2-8 busses",
	.numSpecifications = ARRAY_SIZE(specs),
	.specifications = specs,
	.calculateStaticRequirements = NULL,
	.initialise = NULL,
	.calculateRequirements = calculateRequirements,
	.construct = construct,
	.parameterChanged = NULL,
	.step = step,
	.draw = draw,
	.midiRealtime = NULL,
	.midiMessage = NULL,
	.tags = kNT_tagUtility,
	.hasCustomUi = NULL,
	.customUi = NULL,
	.setupUi = NULL,
	.serialise = serialise,
	.deserialise = deserialise,
	.midiSysEx = NULL,
	.parameterUiPrefix = NULL,
	.parameterString = parameterString,
};

uintptr_t pluginEntry( _NT_selector selector, uint32_t data )
{
	switch ( selector )
	{
	case kNT_selector_version:
		return kNT_apiVersion13;	// nothing newer is used, so older firmware will do
	case kNT_selector_numFactories:
		return 1;
	case kNT_selector_factoryInfo:
		return (uintptr_t)( data == 0 ? &factory : NULL );
	}
	return 0;
}
