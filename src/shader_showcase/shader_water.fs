#version 330 core

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

out vec4 FragColor;

uniform sampler2D texture_diffuse1;
uniform sampler2D texture_specular1;
uniform vec3 viewPos;
uniform float uTime;
uniform vec2 uResolution;

#define TAU 6.28318530718
#define MAX_ITER 5

void main() {
  // vec2 iResolution = vec2(1200, 720);
  // vec2 uv = TexCoords;
  // uv -= 0.5;
  // float d = distance(uv, vec2(0.0)) / abs(sin(uTime));
  // float pct = step(d, 0.1);
  // FragColor = vec4(vec3(pct), 1.0);


  float time = uTime * .5+23.0;
  // uv should be the 0-1 uv of texture...
	// vec2 uv = fragCoord.xy / iResolution.xy;
  vec2 uv = TexCoords;
    
#ifdef SHOW_TILING
	vec2 p = mod(uv*TAU*2.0, TAU)-250.0;
#else
    vec2 p = mod(uv*TAU, TAU)-250.0;
#endif
	vec2 i = vec2(p);
	float c = 1.0;
	float inten = .005;

	for (int n = 0; n < MAX_ITER; n++) 
	{
		float t = time * (1.0 - (3.5 / float(n+1)));
		i = p + vec2(cos(t - i.x) + sin(t + i.y), sin(t - i.y) + cos(t + i.x));
		c += 1.0/length(vec2(p.x / (sin(i.x+t)/inten),p.y / (cos(i.y+t)/inten)));
	}
	c /= float(MAX_ITER);
	c = 1.17-pow(c, 1.4);
	vec3 colour = vec3(pow(abs(c), 8.0));
    colour = clamp(colour + vec3(0.0, 0.35, 0.5), 0.0, 1.0);

	#ifdef SHOW_TILING
	// Flash tile borders...
	vec2 pixel = 2.0 / uResolution.xy;
	uv *= 2.0;
	float f = floor(mod(uTime*.5, 2.0)); 	// Flash value.
	vec2 first = step(pixel, uv) * f;		   	// Rule out first screen pixels and flash.
	uv  = step(fract(uv), pixel);				// Add one line of pixels per tile.
	colour = mix(colour, vec3(1.0, 1.0, 0.0), (uv.x + uv.y) * first.x * first.y); // Yellow line
	#endif
    
	FragColor = vec4(colour, 1.0);
}
