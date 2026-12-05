uniform vec4 lightSources[64];
uniform vec4 lightSourcesColors[64];
uniform int lightSourcesCount;
uniform float ambientLight;
uniform float scale;

// wallmap
uniform sampler2D wallMapTexture;
uniform vec2 wallMapResolution;
uniform vec2 tileMapOffset;

uniform vec2 cameraPosition;
uniform vec2 texSizeInv;
varying vec2 v_texCoord;

const vec2 tileSize = vec2(32, 32);
const float powerBase = 255.0;

const int rayMarchSteps = 64;
const float lightRadius = 2.0 / 16.0;

vec2 map2wall(vec2 p){
	return p / wallMapResolution;
}

float rayMarch(vec2 from, vec2 to){
	to += 0.5;
	vec2 dir = (to - from) / float(rayMarchSteps);
	vec2 point = from;

	vec4 fromCol = texture2D(wallMapTexture, map2wall(from));
	float shadow = 1.0;

	for(int i = 0; i < rayMarchSteps; i++){
		point += dir;

		vec4 pointCol = texture2D(wallMapTexture, map2wall(point));
		
		if (pointCol.r < 0.5){
			shadow = 0.0;
			break;
		}
	}

	float dirOffset = (fromCol.g * 255.0 - 103.0) / 16.0;
	float dirShadow = float(ceil(to.y) > (from.y + dirOffset - fract(dirOffset)));
	shadow = mix(mix(shadow, dirShadow, 1.0 - fromCol.r), dirShadow, fromCol.b);
	return shadow;
}

void main(){
	vec2 screenPoint = v_texCoord / texSizeInv * scale;
	
	vec2 mapPoint = (cameraPosition + screenPoint) / tileSize;

	vec3 light = vec3(0, 0, 0);

	for(int i = 0; i < lightSourcesCount; i++) {
		vec4 sourceInfo = lightSources[i];
		sourceInfo.y += 0.2;
		vec4 sourceColor = lightSourcesColors[i];
		float dist = distance(mapPoint, sourceInfo.xy) / sourceInfo.w;
		//if (dist >= 1.0){
		//	continue;
		//}
		//float shadow0 = rayMarch(mapPoint, sourceInfo.xy);
		//float shadow1 = rayMarch(mapPoint, sourceInfo.xy + vec2(0.0, lightRadius));
		//float shadow2 = rayMarch(mapPoint, sourceInfo.xy - vec2(0.0, lightRadius));
		//float shadow3 = rayMarch(mapPoint, sourceInfo.xy + vec2(lightRadius, 0.0));
		//float shadow4 = rayMarch(mapPoint, sourceInfo.xy - vec2(lightRadius, 0.0));
		//float shadow5 = rayMarch(mapPoint, sourceInfo.xy + vec2( 0.707,  0.707) * lightRadius);
		//float shadow6 = rayMarch(mapPoint, sourceInfo.xy + vec2(-0.707,  0.707) * lightRadius);
		//float shadow7 = rayMarch(mapPoint, sourceInfo.xy + vec2( 0.707, -0.707) * lightRadius);
		//float shadow8 = rayMarch(mapPoint, sourceInfo.xy + vec2(-0.707, -0.707) * lightRadius);
		//float shadow = (
		//	shadow0 +
		//	shadow1 +
		//	shadow2 +
		//	shadow3 +
		//	shadow4// +
		//	//shadow5 +
		//	//shadow6 +
		//	//shadow7 +
		//	//shadow8
		//) / 5.0; // / 9.0;
		light += sourceInfo.z / powerBase *
				 sourceColor.rgb *
				 pow(clamp(1.0 - dist, 0.0, 1.0), sourceColor.a * 2.0)/* *
				 shadow*/;
	}

	light += ambientLight / powerBase;
	
	gl_FragColor = vec4(light, 1.0);
}
