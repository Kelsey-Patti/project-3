//adapted from:https://www.shadertoy.com/view/4dXXzN

uniform float time;
uniform vec2 resolution;

float cosRange(float amt, float range, float minimum) {
	return (((1.0 + cos(radians(amt))) * 0.5) * range) + minimum;
}

void main()
{
    const int zoom = 100;
    const float brightness = 1.0;
	float t = time * 1.25;
	vec2 uv = gl_FragCoord.xy / resolution.xy;
	vec2 p  = (2.0*gl_FragCoord.xy-resolution.xy)/max(resolution.x,resolution.y);
	float ct = cosRange(t*5.0, 3.0, 1.1);
	float xBoost = cosRange(t*0.2, 5.0, 5.0);
	float yBoost = cosRange(t*0.1, 10.0, 5.0);
	float fScale = cosRange(t * 15.5, 1.25, 0.5);
	
	for(int i=1;i<zoom;i++) {
		float _i = float(i);
		vec2 newp=p;
		newp.x+=0.25/_i*sin(_i*p.y+t*cos(ct)*0.5/20.0+0.005*_i)*fScale+xBoost;		
		newp.y+=0.25/_i*sin(_i*p.x+t*ct*0.3/40.0+0.03*float(i+15))*fScale+yBoost;
		p=newp;
	}
	
	vec3 col=vec3(0.5*sin(3.0*p.x)+0.5,0.5*sin(3.0*p.y)+0.5,sin(p.x+p.y));
	col *= brightness;
    
    // Add border
    float vigAmt = 0.8;
    float vignette = (1.-vigAmt*(uv.y-.5)*(uv.y-.5))*(1.-vigAmt*(uv.x-.5)*(uv.x-.5));
	float extrusion = (col.x + col.y + col.z) / 4.0;
    extrusion *= 1.5;
    extrusion *= vignette;
    
	vec3 blueTint = vec3(0.12, 0.22, 0.40);
    col = mix(col, blueTint, 0.35);

    gl_FragColor = vec4(col, extrusion);
}