#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
// 控制当前 vertex 的 4 个 Bone 的 id
layout (location = 3) in ivec4 boneIds;
// 以及对应的 weights
layout (location = 4) in vec4 boneWeights;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

const int MX_NR_BONES = 100;
const int MX_NR_BONE_INFLUENCE = 4; // TODO: break this limitation
// 实时计算的所有 Bone 的 transform, 通过 uniform 传入
uniform mat4 finalBoneTransforms[MX_NR_BONES];

void main() {
  FragPos = vec3(model * vec4(aPos, 1.0f));
  Normal = mat3(transpose(inverse(model))) * aNormal;
  TexCoords = aTexCoords;

  vec4 totalPosition = vec4(0.0f);
  if (boneIds[0] == -1)
    totalPosition = vec4(aPos, 1.0f);
  else
    // 对所有控制该 vertex 的 bones 进行加权计算
    for (int i = 0; i < MX_NR_BONE_INFLUENCE; i++) {
      if (boneIds[i] == -1) continue;
      if (boneIds[i] >= MX_NR_BONES) {
        totalPosition = vec4(aPos, 1.0f);
        break;
      }
      int boneId = boneIds[i];
      mat4 boneTransform = finalBoneTransforms[boneId];
      float boneWeight = boneWeights[i];
      totalPosition += boneTransform * vec4(aPos, 1.0f) * boneWeight;
    }

  gl_Position = projection * view * model * totalPosition;
};
