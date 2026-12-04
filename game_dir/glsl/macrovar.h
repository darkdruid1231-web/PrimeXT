/*
macrovar.h - low frequency brightness/hue variation to hide texture tiling
Copyright (C) 2026

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
*/

#ifndef MACROVAR_H
#define MACROVAR_H

// Self-contained: needs nothing but texture coordinates in "texture repeats" units
// (1.0 == one repeat of the diffuse map). Enable with #define HAS_MACRO_VARIATION.
//
// A repeating texture is obvious because the same pattern recurs at a fixed
// period. Modulating the albedo with noise whose period is several times
// longer than the texture makes each repeat look slightly different.

#ifndef MACRO_SCALE
#define MACRO_SCALE		0.17	// noise cells per texture repeat (lower == larger patches)
#endif

#ifndef MACRO_STRENGTH
#define MACRO_STRENGTH	0.28	// +- brightness variation, 0.0 disables
#endif

#ifndef MACRO_HUE_SHIFT
#define MACRO_HUE_SHIFT	0.06	// warm/cool tint amount relative to strength
#endif

float MacroHash( vec2 p )
{
	// Dave Hoskins' hash without sine, stable across GPUs
	vec3 p3 = fract( vec3( p.xyx ) * 0.1031 );
	p3 += dot( p3, p3.yzx + 33.33 );
	return fract(( p3.x + p3.y ) * p3.z );
}

float MacroNoise( vec2 p )
{
	vec2 i = floor( p );
	vec2 f = fract( p );
	vec2 u = f * f * ( 3.0 - 2.0 * f );

	float a = MacroHash( i );
	float b = MacroHash( i + vec2( 1.0, 0.0 ));
	float c = MacroHash( i + vec2( 0.0, 1.0 ));
	float d = MacroHash( i + vec2( 1.0, 1.0 ));

	return mix( mix( a, b, u.x ), mix( c, d, u.x ), u.y );
}

// returns a multiplier close to 1.0, to be applied to albedo.rgb
vec3 MacroVariation( vec2 uv )
{
	vec2 p = uv * MACRO_SCALE;
	float n = MacroNoise( p ) * 0.65 + MacroNoise( p * 2.71 + 17.3 ) * 0.35;
	float k = ( n - 0.5 ) * 2.0;	// -1..1, roughly

	// brightness plus a slight warm<->cool shift
	vec3 tint = vec3( 1.0 + k * MACRO_HUE_SHIFT, 1.0, 1.0 - k * MACRO_HUE_SHIFT );
	return max( vec3( 0.0 ), ( 1.0 + k * MACRO_STRENGTH ) * tint );
}

#endif // MACROVAR_H
