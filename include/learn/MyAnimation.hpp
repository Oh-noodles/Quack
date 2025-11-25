#include "assimp/anim.h"
#include "glm/detail/type_vec.hpp"
#include "glm/fwd.hpp"
#include "glm/gtc/quaternion.hpp"
#include "glm/gtx/quaternion.hpp"
#include <cassert>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <learn/assimp_glm_helpers.hpp>
#include <map>
#include <vector>

using namespace std;

struct ChannelData {
  vector<aiVectorKey> positions;
  vector<aiVectorKey> scalings;
  vector<aiQuatKey> rotations;
};

class MyAnimation {
private:
  map<string, ChannelData> _channelMap;


public:
  double duration;
  double ticksPerSecond;

  MyAnimation() {}

  MyAnimation(aiAnimation *aAnimation) {
    duration = aAnimation->mDuration;
    ticksPerSecond = aAnimation->mTicksPerSecond;

    for (int i = 0; i < aAnimation->mNumChannels; i++) {
      aiNodeAnim *aNodeAnim = aAnimation->mChannels[i];
      string nodeName = aNodeAnim->mNodeName.data;
      ChannelData chData;
      for (int i = 0; i < aNodeAnim->mNumPositionKeys; i++) {
        chData.positions.push_back(aNodeAnim->mPositionKeys[i]);
      }
      for (int i = 0; i < aNodeAnim->mNumScalingKeys; i++) {
        chData.scalings.push_back(aNodeAnim->mScalingKeys[i]);
      }
      for (int i = 0; i < aNodeAnim->mNumRotationKeys; i++) {
        chData.rotations.push_back(aNodeAnim->mRotationKeys[i]);
      }
      _channelMap.insert({nodeName, chData});
    }
  }

  ChannelData *getChannel(string boneName) {
    if (_channelMap.find(boneName) == _channelMap.end())
      return nullptr;

    return &(_channelMap[boneName]);
  }

  int getIndex(vector<aiVectorKey> positions, float animationTime) {
    for (int index = 0; index < positions.size() - 1; index++)
      if (animationTime < positions[index + 1].mTime)
        return index;
    assert(0);
  }

  int getIndex(vector<aiQuatKey> rotations, float animationTime) {
    for (int index = 0; index < rotations.size() - 1; index++)
      if (animationTime < rotations[index + 1].mTime)
        return index;
    assert(0);
  }

  float getScaleFactor(float lastTimeStamp, float nextTimeStamp,
                       float animationTime) {
    return (animationTime - lastTimeStamp) / (nextTimeStamp - lastTimeStamp);
  }

  glm::mat4 interpPosition(string boneName, float animationTime) {
    ChannelData *chData = getChannel(boneName);
    if (chData == nullptr)
      assert("can't find channel for bone");

    vector<aiVectorKey> positions = chData->positions;
    if (positions.size() == 1)
      return glm::translate(glm::mat4(1.0f),
                            AssimpGLMHelpers::GetGLMVec(positions[0].mValue));

    int p0Index = getIndex(positions, animationTime);
    int p1Index = p0Index + 1;
    float scaleFactor = getScaleFactor(positions[p0Index].mTime,
                                       positions[p1Index].mTime, animationTime);
    glm::vec3 finalPosition = glm::mix(
        AssimpGLMHelpers::GetGLMVec(positions[p0Index].mValue),
        AssimpGLMHelpers::GetGLMVec(positions[p1Index].mValue), scaleFactor);
    return glm::translate(glm::mat4(1.0f), finalPosition);
  }

  glm::mat4 interpScaling(string boneName, float animationTime) {
    ChannelData *chData = getChannel(boneName);
    if (chData == nullptr)
      assert("can't find channel for bone");

    vector<aiVectorKey> scalings = chData->scalings;
    if (scalings.size() == 1)
      return glm::scale(glm::mat4(1.0f),
                            AssimpGLMHelpers::GetGLMVec(scalings[0].mValue));

    int p0Index = getIndex(scalings, animationTime);
    int p1Index = p0Index + 1;
    float scaleFactor = getScaleFactor(scalings[p0Index].mTime,
                                       scalings[p1Index].mTime, animationTime);
    glm::vec3 finalScaling = glm::mix(
        AssimpGLMHelpers::GetGLMVec(scalings[p0Index].mValue),
        AssimpGLMHelpers::GetGLMVec(scalings[p1Index].mValue), scaleFactor);
    return glm::scale(glm::mat4(1.0f), finalScaling);
  }

  glm::mat4 interpRotation(string boneName, float animationTime) {
    ChannelData *chData = getChannel(boneName);
    if (chData == nullptr)
      assert("can't find channel for bone");
    vector<aiQuatKey> rotations = chData->rotations;
    if (rotations.size() == 1) {
      auto rotation =
          glm::normalize(AssimpGLMHelpers::GetGLMQuat(rotations[0].mValue));
      return glm::toMat4(rotation);
    }

    int p0Index = getIndex(rotations, animationTime);
    int p1Index = p0Index + 1;
    float scaleFactor = getScaleFactor(rotations[p0Index].mTime,
                                       rotations[p1Index].mTime, animationTime);
    glm::quat finalRotation = glm::slerp(
        AssimpGLMHelpers::GetGLMQuat(rotations[p0Index].mValue),
        AssimpGLMHelpers::GetGLMQuat(rotations[p1Index].mValue), scaleFactor);
    finalRotation = glm::normalize(finalRotation);
    return glm::toMat4(finalRotation);
  }
};
