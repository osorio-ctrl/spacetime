#version 450
layout(location=0) in vec2 local;
layout(location=1) flat in vec3 energy;
layout(location=0) out vec4 light;

void main() {
    float rr=dot(local,local);
    float gaussian=max(0.,exp2(-7.*rr)-.0078125);
    light=vec4(energy*gaussian,0.);
}
