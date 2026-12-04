/*
stochastic.h - non-repeating texture sampling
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

#ifndef STOCHASTIC_H
#define STOCHASTIC_H

// Breaks the visible repetition of tiled textures by sampling the same texture
// twice at pseudo-random offsets (picked from a low frequency noise field)
// and blending the two. Based on Inigo Quilez's "texture repetition" technique.
//
// Notes:
// - Needs GL_REPEAT wrapping. Offsets only translate the lookup, so tangent space of
//   normal maps stays valid and the same offsets can be used for every map of a material.
// - Gradients come from the *unperturbed* uv, so mip selection stays continuous
//   and there are no seams at cell borders.
// - Costs 2 texture fetches instead of 1.
// - Works well on noise-like textures (concrete, dirt, rock, grass). It duplicates and shuffles
//   features of structured ones (stripes, ladders, doors, signs), so it must not be applied blindly.

// Parallax mapping marches through the height field using the original uv, so mixing it with
// shifted lookups would desync albedo from height. Liquids animate their own uv.
#if defined( HAS_STOCHASTIC_TILING ) && ( defined( PARALLAX_SIMPLE ) || defined( PARALLAX_OCCLUSION ) || defined( LIQUID_SURFACE ))
#undef HAS_STOCHASTIC_TILING
#endif

#ifndef STOCHASTIC_CELL_SCALE
#define STOCHASTIC_CELL_SCALE	0.35	// noise cells per texture repeat
#endif

float StochasticHash( vec2 p )
{
	vec3 p3 = fract( vec3( p.xyx ) * 0.1031 );
	p3 += dot( p3, p3.yzx + 33.33 );
	return fract(( p3.x + p3.y ) * p3.z );
}

float StochasticNoise( vec2 p )
{
	vec2 i = floor( p );
	vec2 f = fract( p );
	vec2 u = f * f * ( 3.0 - 2.0 * f );

	return mix( mix( StochasticHash( i ), StochasticHash( i + vec2( 1.0, 0.0 )), u.x ),
		mix( StochasticHash( i + vec2( 0.0, 1.0 )), StochasticHash( i + vec2( 1.0, 1.0 )), u.x ), u.y );
}

vec4 StochasticTexture( sampler2D tex, vec2 uv )
{
	float k = StochasticNoise( uv * STOCHASTIC_CELL_SCALE );
	float index = k * 8.0;
	float i = floor( index );
	float f = fract( index );

	vec2 offa = sin( vec2( 3.0, 7.0 ) * ( i + 0.0 ));
	vec2 offb = sin( vec2( 3.0, 7.0 ) * ( i + 1.0 ));

	vec2 dx = dFdx( uv );
	vec2 dy = dFdy( uv );

	vec4 cola = textureGrad( tex, uv + offa, dx, dy );
	vec4 colb = textureGrad( tex, uv + offb, dx, dy );

	// the difference term keeps contrast higher than a plain cross-fade
	float t = smoothstep( 0.2, 0.8, f - 0.1 * dot( cola.rgb - colb.rgb, vec3( 1.0 )));
	return mix( cola, colb, t );
}

#endif // STOCHASTIC_H
