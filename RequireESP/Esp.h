#ifndef ESP_H
#define ESP_H

#define RAD2DEG(x) ((float)(x) * (float)(180.f / IM_PI))
#define DEG2RAD(x) ((float)(x) * (float)(IM_PI / 180.f))
#include <unordered_map>

#include "./load/globals.h"
#include "Offsets.hpp"
#include "ManagedCall.h"
#include "PlayerDictionary.h"

ImU32 color = IM_COL32(255, 255, 255, 150);

static inline ImVec2 operator*(const ImVec2& lhs, const float rhs) { return ImVec2(lhs.x * rhs, lhs.y * rhs); }
static inline ImVec2 operator/(const ImVec2& lhs, const float rhs) { return ImVec2(lhs.x / rhs, lhs.y / rhs); }
static inline ImVec2 operator+(const ImVec2& lhs, const float rhs) { return ImVec2(lhs.x + rhs, lhs.y + rhs); }
static inline ImVec2 operator+(const ImVec2& lhs, const ImVec2& rhs) { return ImVec2(lhs.x + rhs.x, lhs.y + rhs.y); }
static inline ImVec2 operator-(const ImVec2& lhs, const ImVec2& rhs) { return ImVec2(lhs.x - rhs.x, lhs.y - rhs.y); }
static inline ImVec2 operator-(const ImVec2& lhs, const float rhs) { return ImVec2(lhs.x - rhs, lhs.y - rhs); }
static inline ImVec2 operator*(const ImVec2& lhs, const ImVec2& rhs) { return ImVec2(lhs.x * rhs.x, lhs.y * rhs.y); }
static inline ImVec2 operator/(const ImVec2& lhs, const ImVec2& rhs) { return ImVec2(lhs.x / rhs.x, lhs.y / rhs.y); }
static inline ImVec2& operator*=(ImVec2& lhs, const float rhs) {
    lhs.x *= rhs;
    lhs.y *= rhs;
    return lhs;
}
static inline ImVec2& operator/=(ImVec2& lhs, const float rhs) {
    lhs.x /= rhs;
    lhs.y /= rhs;
    return lhs;
}
static inline ImVec2& operator+=(ImVec2& lhs, const ImVec2& rhs) {
    lhs.x += rhs.x;
    lhs.y += rhs.y;
    return lhs;
}
static inline ImVec2& operator-=(ImVec2& lhs, const ImVec2& rhs) {
    lhs.x -= rhs.x;
    lhs.y -= rhs.y;
    return lhs;
}
static inline ImVec2& operator*=(ImVec2& lhs, const ImVec2& rhs) {
    lhs.x *= rhs.x;
    lhs.y *= rhs.y;
    return lhs;
}
static inline ImVec2& operator/=(ImVec2& lhs, const ImVec2& rhs) {
    lhs.x /= rhs.x;
    lhs.y /= rhs.y;
    return lhs;
}
static inline ImVec4 operator+(const ImVec4& lhs, const ImVec4& rhs) { return ImVec4(lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z, lhs.w + rhs.w); }
static inline ImVec4 operator-(const ImVec4& lhs, const ImVec4& rhs) { return ImVec4(lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z, lhs.w - rhs.w); }
static inline ImVec4 operator*(const ImVec4& lhs, const ImVec4& rhs) { return ImVec4(lhs.x * rhs.x, lhs.y * rhs.y, lhs.z * rhs.z, lhs.w * rhs.w); }

template <typename T>
inline T clamp(const T& n, const T& lower, const T& upper) {
    return std::max(lower, std::min(n, upper));
}


inline float lerp(float a, float b, float f) { return ::clamp<float>(a + f * (b - a), a > b ? b : a, a > b ? a : b); }

inline ImColor collerp(ImColor a, ImColor b, float f) { return {a.Value.x + f * (b.Value.x - a.Value.x), a.Value.y + f * (b.Value.y - a.Value.y), a.Value.z + f * (b.Value.z - a.Value.z), a.Value.w + f * (b.Value.w - a.Value.w)}; }

bool ESPEnable = false, ESPLine = false, ESPBox = false, ESP2DBox = false, ESP3DBox = false, ESP3DBox2 = false, Fov = false;
bool ESPCount = false, ESPArrow = false, ESPArrow2 = false, ESPHealth = false, ESPHealth2 = false, ESPName = false;
bool ESPOutline = false, ESPDistance = false, ESPDistance2 = false, RS = false;

// Formato da box (0 = arredondada, 1 = retangular, 2 = com cantos)
extern int ESPBoxShape;

// Posição da barra de vida (0 = esquerda, 1 = direita)
extern int ESPHealthPosition;

// Sombra no nome (0 = com sombra)
extern int ESPNameShadow;

// Fonte usada para ESPName
extern ImFont* _espFont;

float sliderDistanceValue = 300.0f;
float AimbotFOV = 90.0f;
int AimCheck = 0;
int AimType = 0;
int AimWhen = 1;
bool Aimbot = false;
float AimDis = 150.0f;
bool Enable = true;
bool isAiming = false;
bool IgnoreBots = false;   // Pode ser ligado/desligado pelo menu
int AimMode = 1;           // 0 = Mais próximo do jogador | 1 = Mais próximo do centro da mira
bool IgnoreKnocked = false; // Ignora inimigos derrubados (knocked)
bool LockVisibleOnly = true;
int AimTarget = 0;
bool ESPSkeleton = false;
bool SilentAim = false;
bool LimitToFOV = false;
bool enableESP = false;
float AimSpeed = 1.0f; // Valor entre 0.0f e 1.0f — 1.0 mira instantaneamente, 0.1 é bem lento
float AimOffX = -0.25f; // Aim compensation (meters): positive = aim RIGHT of the bone.
                        // Shots land right+low of the aim point (bullet spawn offset),
                        // so the default aims left to cancel it. Tune in menu.
float AimOffY = 0.35f;  // Aim compensation (meters): positive = aim ABOVE the bone.
bool AutoFire = false;
float AutoFireDelay = 80.0f;
float AutoFirePosX = 82.0f;
float AutoFirePosY = 62.0f;
float AutoFireRadius = 60.0f;
float colorVisible[4]   = { 0.8f, 0.498f, 1.0f, 1.0f };  // Roxo claro
float colorInvisible[4] = { 0.8f, 0.498f, 1.0f, 1.0f };  // Mesmo roxo claro

void* get_main() {
    return OB56::call<void*>(Offsets::get_main);
}

void* get_transform(void* obj) {
    return obj ? OB56::call<void*>(Offsets::get_transform,obj) : nullptr;
}

void* get_transformNode(void* obj) {
    return obj ? OB56::call<void*>(Offsets::get_transformNode,obj) : nullptr;
}

Vector3 WorldToViewpoint(void* cam, Vector3 pos, int eye) {
    (void)eye;
    return cam ? OB56::call<Vector3>(Offsets::WorldToViewpoint,cam,pos) : Vector3();
}

Vector3 get_position(void* obj) {
    return obj ? OB56::call<Vector3>(Offsets::get_position,obj) : Vector3();
}

bool IsTeammate(void* player) {
    return player && OB56::call<bool>(Offsets::Team,player,false);
}

bool IsLocalPlayer(void* player) {
    return player && OB56::call<bool>(Offsets::Local,player);
}

ImVec2 world2screen_i(Vector3 pos) {
    auto cam = get_main();
    if (!cam) return {0, 0};

    Vector3 worldPoint = WorldToViewpoint(cam, pos, 2);
    Vector3 location;

    CGFloat screenWidth = [UIScreen mainScreen].bounds.size.width;
    CGFloat screenHeight = [UIScreen mainScreen].bounds.size.height;

    location.x = screenWidth * worldPoint.x;
    location.y = screenHeight - (screenHeight * worldPoint.y);
    location.z = worldPoint.z;

    return {location.x, location.y};
}

ImVec2 world2screen_c(Vector3 pos, bool& checker) {
    auto cam = get_main();
    if (!cam) return {0, 0};

    Vector3 worldPoint = WorldToViewpoint(cam, pos, 2);
    Vector3 location;

    CGFloat screenWidth = [UIScreen mainScreen].bounds.size.width;
    CGFloat screenHeight = [UIScreen mainScreen].bounds.size.height;

    location.x = screenWidth * worldPoint.x;
    location.y = screenHeight - (screenHeight * worldPoint.y);
    location.z = worldPoint.z;

    checker = location.z > 1;
    return {location.x, location.y};
}

int get_HP(void* player) {
    return player ? OB56::call<int>(Offsets::get_HP,player) : 0;
}

int get_maxHP(void* player) {
    return player ? OB56::call<int>(Offsets::get_maxHP,player) : 0;
}

bool get_isLiving(void* player) {
    if (get_HP(player) > 0) {
        return true;
    } else {
        return false;
    }
}

monoString* get_Nickname(void* player) {
    return player ? OB56::call<monoString*>(Offsets::Nickname,player) : nullptr;
}

std::string monoStringToStdString(monoString* mStr) {
    if (mStr == nullptr) return "";
    const char* s=mStr->toCString();
    return s ? std::string(s) : std::string();
}

std::string getPlayerNickname(void* player) {
    if (player == nullptr) return "";
    monoString* mStr = get_Nickname(player);
    return monoStringToStdString(mStr);
}

bool get_IsDieing(void* player) {
    return player && OB56::call<bool>(Offsets::get_IsDieing,player);
}

bool get_IsVisible(void* player) {
    return player && OB56::call<bool>(Offsets::get_IsVisible,player);
}

void* GetLocalPlayer(void* game) {
    (void)game;
    return OB56::call<void*>(Offsets::GetLocalPlayer);
}

void* Curent_Match() {
    return OB56::call<void*>(Offsets::CurrentMatch);
}

void* Camera_main() {
    return get_main();
}

Quaternion GetRotation(void* transform) {
    return transform ? OB56::call<Quaternion>(Offsets::GetRotation,transform) : Quaternion();
}

bool get_isLocalTeam(void* player) {
    return IsTeammate(player);
}

bool get_IsSighting(void* player) {
    return player && OB56::call<bool>(Offsets::get_IsSighting,player);
}

bool get_IsFiring(void* player) {
    return player && OB56::call<bool>(Offsets::get_IsFiring,player);
}

Vector3 WorldToScreenPoint(void* worldCam, Vector3 worldPos) {
    return worldCam ? OB56::call<Vector3>(Offsets::WorldToScreenPoint,worldCam,worldPos) : Vector3();
}

void* GetHeadPositions(void* player) {
    return player ? OB56::call<void*>(Offsets::GetHeadPositions,player) : nullptr;
}

void* Component_GetTransform(void* component) {
    return get_transform(component);
}

Quaternion GetRotationToTheLocation(Vector3 Target, float Height, Vector3 MyEnemy)
{
    return Quaternion::LookRotation((Target + Vector3(0, Height, 0)) - MyEnemy, Vector3(0, 1, 0));
}

static Vector3 GetHeadPosition(void* player) {
    return get_position(GetHeadPositions(player));
}

Vector3 GetNeckPosition(void* player) {
    Vector3 head = GetHeadPosition(player);
    Vector3 foot = get_position(Component_GetTransform(player));

    if (foot == Vector3(0, 0, 0)) {
        foot = Vector3(head.x, head.y - 1.0f, head.z);
    }

    float proportion = 0.9f; // Pescoço
    return head + (foot - head) * proportion;
}

Vector3 GetChestPosition(void* player) {
    Vector3 head = GetHeadPosition(player);
    Vector3 foot = get_position(Component_GetTransform(player));

    if (foot == Vector3(0, 0, 0)) {
        foot = Vector3(head.x, head.y - 1.0f, head.z);
    }

    float proportion = 0.75f; // Peito
    return head + (foot - head) * proportion;
}

Vector3 GetHipPosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::HipTF,player) : nullptr);
}

Vector3 GetLeftShoulderPosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::LeftShoulderTF,player) : nullptr);
}

Vector3 GetRightShoulderPosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::RightShoulderTF,player) : nullptr);
}

Vector3 GetLeftAnklePosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::LeftAnkleTF,player) : nullptr);
}

Vector3 GetRightAnklePosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::RightAnkleTF,player) : nullptr);
}

Vector3 GetLeftToePosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::LeftToeTF,player) : nullptr);
}

Vector3 GetRightToePosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::RightToeTF,player) : nullptr);
}

Vector3 GetLeftHandPosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::LeftHandTF,player) : nullptr);
}

Vector3 GetRightHandPosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::RightHandTF,player) : nullptr);
}

Vector3 GetRightForeArmPosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::RightForeArmTF,player) : nullptr);
}

Vector3 GetLeftForeArmPosition(void* player) {
    return get_position(player ? OB56::call<void*>(Offsets::LeftForeArmTF,player) : nullptr);
}

static Vector3 CameraMain(void* player) {
    if (!player) return Vector3();
    void* tf = *reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(player)+Offsets::CameraMain);
    return get_position(tf);
}

Vector3 getPosition(void *transform) {
    return get_position(Component_GetTransform(transform));
}   

static Vector3 GetForward(void* transform) {
    return transform ? OB56::call<Vector3>(Offsets::GetForward,transform) : Vector3();
}

bool isFov(Vector3 vec1, Vector3 vec2, float diameter) {
    int x = vec1.x;
    int y = vec1.y;

    int x0 = vec2.x;
    int y0 = vec2.y;

    float radius = diameter / 2.0f; // Tính toán bán kính từ đường kính

    if ((pow(x - x0, 2) + pow(y - y0, 2)) <= pow(radius, 2)) {
        return true;
    } else {
        return false;
    }
}

Vector3 GetPlayerLocation(void* player) {
    Vector3 location;
    location = get_position(get_transform(player));
    return location;
}

bool IsClientBot(void* player) {
    return player && *reinterpret_cast<const bool*>(reinterpret_cast<uintptr_t>(player)+Offsets::IsClientBot);
}

bool IsAvatar(void* player) {
    return player && OB56::call<bool>(Offsets::IsAvatarReady,player);
}

bool ShouldIgnoreEnemy(void* enemy) {
    if (!enemy) return true;
    if (IgnoreBots && IsClientBot(enemy)) return true;
    if (IgnoreKnocked && get_IsDieing(enemy)) return true;
    if (get_HP(enemy) <= 0) return true;
    return false;
}

std::vector<void*> players;
void clearPlayers() {
    std::vector<void*> validPlayers;

    for (auto player : players) {
        if (!player) continue;
        if (!get_isLiving(player)) continue;
        if (get_HP(player) <= 0) continue;
        if (ShouldIgnoreEnemy(player)) continue;

        validPlayers.push_back(player);
    }

    players = validPlayers;
}


bool playerFind(void* pl) {
    if (pl != NULL) {
        for (int i = 0; i < players.size(); i++) {
            if (pl == players[i]) return true;
        }
    }
    return false;
}

static void* Player_GetHeadCollider(void* player) {
    return player ? OB56::call<void*>(Offsets::Player_GetHeadCollider,player) : nullptr;
}

static Vector3 Transform_GetPosition(void* transform) {
    return get_position(transform);
}

static void* GetTransform(void* player) {
    return get_transform(player);
}





bool IsVisible(void* player) {
    return get_IsVisible(player);
}

static bool TransformIsSelfOrChild(void* tf, void* rootTf) {
    if (!tf || !rootTf) return false;
    if (tf == rootTf) return true;
    return OB56::call<bool>(Offsets::TransformIsChildOf, tf, rootTf);
}

struct WallCheckState {
    int blockedStreak = 0;
    CFTimeInterval lastTime = -1.0;
    bool lastResult = false;
};
static std::unordered_map<void*, WallCheckState> g_wallCheckStates;

static void PruneWallCheckStates(const std::vector<void*>& alive) {
    for (auto it = g_wallCheckStates.begin(); it != g_wallCheckStates.end();) {
        if (std::find(alive.begin(), alive.end(), it->first) == alive.end()) it = g_wallCheckStates.erase(it);
        else ++it;
    }
}

// Raw single-frame result: ray from own head to the aim point, stepping over
// own colliders (head/weapon) instead of blindly offsetting the origin.
static bool IsBlockedByWallRaw(void* localPlayer, void* targetPlayer, Vector3 targetPos) {
    if (!localPlayer) return false;

    Vector3 origin = GetHeadPosition(localPlayer);
    if (!std::isfinite(origin.x) || !std::isfinite(origin.y) || !std::isfinite(origin.z)) return false;

    float totalDist = Vector3::Distance(origin, targetPos);
    if (totalDist < 1.2f) return false;
    Vector3 dir = Vector3::Normalized(targetPos - origin);
    if (dir == Vector3::Zero()) return false;

    void* localRootTf = GetTransform(localPlayer);
    void* localHeadTf = GetHeadPositions(localPlayer);
    void* localHeadCollider = Player_GetHeadCollider(localPlayer);
    void* localModelRoot = localHeadTf ? OB56::call<void*>(Offsets::TransformGetRoot, localHeadTf) : localRootTf;

    void* targetRootTf = targetPlayer ? GetTransform(targetPlayer) : nullptr;
    void* targetHeadTf = targetPlayer ? GetHeadPositions(targetPlayer) : nullptr;
    void* targetHeadCollider = targetPlayer ? Player_GetHeadCollider(targetPlayer) : nullptr;
    void* targetModelRoot = targetHeadTf ? OB56::call<void*>(Offsets::TransformGetRoot, targetHeadTf) : targetRootTf;
    // If both models share one scene container, model-root matching is useless.
    bool modelRootsDistinct = !localModelRoot || !targetModelRoot || localModelRoot != targetModelRoot;

    const float kSurfaceStep = 0.12f; // step just past a skipped surface
    const float kNearTargetGrace = 0.4f; // hits this close to the aim point don't count

    float consumed = 0.0f;
    for (int iter = 0; iter < 5; ++iter) {
        float remaining = totalDist - consumed;
        if (remaining <= kNearTargetGrace) return false;

        Vector3 segOrigin = origin + dir * consumed;
        uint8_t hitBuf[128] = {};
        // QueryTriggerInteraction.Ignore = 1
        bool hit = OB56::call<bool>(Offsets::PhysicsRaycastHitQTI, segOrigin, dir, hitBuf, remaining, -1, 1);
        if (!hit) return false;

        float hitDist = *reinterpret_cast<float *>(hitBuf + 28); // RaycastHit.m_Distance @28
        float absHitDist = consumed + hitDist;

        void* collider = OB56::call<void*>(Offsets::RaycastHitGetCollider, hitBuf);
        if (!collider) {
            // No collider info: first-segment near hits are assumed to be ours.
            if (iter == 0 && hitDist < 0.6f) { consumed = absHitDist + kSurfaceStep; continue; }
            return absHitDist < totalDist - kNearTargetGrace;
        }

        if (targetHeadCollider && collider == targetHeadCollider) return false;

        void* hitTf = OB56::call<void*>(Offsets::RaycastHitGetTransform, hitBuf);
        if (!hitTf) hitTf = get_transform(collider);

        bool isSelf = false;
        if (collider == localHeadCollider) isSelf = true;
        else if (TransformIsSelfOrChild(hitTf, localRootTf)) isSelf = true;
        else if (TransformIsSelfOrChild(hitTf, localHeadTf)) isSelf = true;
        else if (modelRootsDistinct && TransformIsSelfOrChild(hitTf, localModelRoot)) isSelf = true;

        if (!isSelf && hitTf && iter == 0 && absHitDist < 0.6f) {
            // Fallback: near hit on a transform hugging our own player = carried weapon/body part.
            Vector3 localPos = GetPlayerLocation(localPlayer);
            Vector3 hitTfPos = get_position(hitTf);
            if (std::isfinite(hitTfPos.x) && Vector3::Distance(hitTfPos, localPos) < 1.5f) isSelf = true;
        }

        if (isSelf) { consumed = absHitDist + kSurfaceStep; continue; }

        if (targetPlayer) {
            bool isEnemy = TransformIsSelfOrChild(hitTf, targetRootTf) ||
                           TransformIsSelfOrChild(hitTf, targetHeadTf) ||
                           (modelRootsDistinct && TransformIsSelfOrChild(hitTf, targetModelRoot));
            if (isEnemy) return false;
        }

        if (OB56::call<bool>(Offsets::ColliderGetIsTrigger, collider)) {
            consumed = absHitDist + kSurfaceStep;
            continue;
        }

        // Real world geometry (or another character) in front of the target.
        return absHitDist < totalDist - kNearTargetGrace;
    }
    return false;
}

// Stabilized wrapper: "blocked" needs 3 consecutive frames, unblocking is
// immediate. Repeated calls for the same enemy within one frame (DrawEsp DBG
// + AimbotRun) reuse the first result instead of double-counting strikes.
bool IsBlockedByWall(void* localPlayer, void* targetPlayer, Vector3 targetPos) {
    bool raw = IsBlockedByWallRaw(localPlayer, targetPlayer, targetPos);
    if (!targetPlayer) return raw;

    CFTimeInterval now = CACurrentMediaTime();
    WallCheckState& st = g_wallCheckStates[targetPlayer];
    if (st.lastTime >= 0.0f && (now - st.lastTime) < 0.005) return st.lastResult;
    if (st.lastTime < 0.0f || (now - st.lastTime) > 0.5) st.blockedStreak = 0;
    st.lastTime = now;
    if (raw) {
        if (st.blockedStreak < 99) st.blockedStreak++;
        st.lastResult = st.blockedStreak >= 3;
    } else {
        st.blockedStreak = 0;
        st.lastResult = false;
    }
    return st.lastResult;
}

bool IsWithinFOV(float x, float y, float centerX, float centerY, float fovRadius) {
    float dx = x - centerX;
    float dy = y - centerY;
    return (dx * dx + dy * dy) <= (fovRadius * fovRadius);
}

Quaternion GetRotationToLocation(Vector3 targetLocation, float y_bias, Vector3 myLoc) {
    Vector3 direction = (targetLocation + Vector3(0, y_bias, 0)) - myLoc;
    return Quaternion::LookRotation(direction, Vector3::Up());
}

static void set_aim(void* player, Quaternion look) {
    if (player) OB56::call<void>(Offsets::set_aim,player,look,false);
}

void* targetEnemy = nullptr;
static float lastTargetChangeTime = 0.0f;

bool IsTargetInPlayerView(void* player, void* target) {
    Vector3 playerForward = GetForward(Component_GetTransform(Camera_main())); 
    Vector3 playerToTarget = Vector3::Normalized(GetHeadPosition(target) - CameraMain(player));
    float angle = RAD2DEG(acos(fmaxf(-1.0f,fminf(1.0f,Vector3::Dot(playerForward, playerToTarget)))));

    return angle <= AimbotFOV / 6.0f;
}

struct BoneMovementTracker {
    Vector3 lastHip;
    int framesMoved = 0;
};

static std::unordered_map<void*, BoneMovementTracker> boneHistory;

std::vector<void*> GetEnemies(void* match) {
    std::vector<void*> enemies;

    if (!match) return enemies;

    void* localPlayer = GetLocalPlayer(match);
    if (!localPlayer) return enemies;

    IL2CppPlayerDict dict(*reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(match)+Offsets::MatchPlayers));
    if (!dict.isValid()) return enemies;
    for (int i = 0; i < dict.getCount(); ++i) {
        void* player = dict.getPlayer(i);
        if (!player || player == localPlayer) continue;

        if (IsTeammate(player)) continue;
        if (!get_main()) continue;
        if (!IsAvatar(player)) continue; 
        if (get_maxHP(player) <= 0 || get_HP(player) <= 0) continue;
        if (!get_isLiving(player)) continue;
        if (!GetTransform(player)) continue;

        Vector3 pos = GetPlayerLocation(player);
        if ((pos.x == 0 && pos.y == 0 && pos.z == 0) ||
            !std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z)) continue;
        if (fabs(pos.x) > 10000 || fabs(pos.y) > 10000 || fabs(pos.z) > 10000) continue;

        Vector3 localPos = GetPlayerLocation(localPlayer);
        float distance = Vector3::Distance(pos, localPos);
        if (distance > 150.0f) continue;

        enemies.push_back(player);
    }

    return enemies;
}

void ClearBoneHistory() {
    boneHistory.clear();
}

void DrawText2(ImFont * _espFont, float fontSize, ImVec2 position, ImColor Color, const char *text, ImColor colorFilled)
{
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(position.x - 3, position.y - 3), 
                                                  ImVec2(position.x + _espFont->CalcTextSizeA(fontSize, MAXFLOAT, 0.0f, text).x + 3, 
                                                         position.y + 12), colorFilled, 0, 0);
    ImDrawList* draw_list = ImGui::GetForegroundDrawList();
    draw_list->AddText(NULL, fontSize, position, Color, text);
}

void DrawEsp() {
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();

    CGFloat screenWidth = [UIScreen mainScreen].bounds.size.width;
    CGFloat screenHeight = [UIScreen mainScreen].bounds.size.height;
    ImVec2 screenCenter(screenWidth / 2.0f, screenHeight / 2.0f);

    void* CurrentMatch = Curent_Match();
    void* LocalPlayer = GetLocalPlayer(CurrentMatch);
    void* Camera = Camera_main();
    void* mainCamera = get_main();

    if (!CurrentMatch) {
        ClearBoneHistory();
    }

    if (!LocalPlayer || !Camera || !mainCamera) {
        players.clear();
        targetEnemy = nullptr;
        return;
    }

    std::vector<void*> currentPlayers = GetEnemies(CurrentMatch);
    if (currentPlayers.empty()) { targetEnemy = nullptr; return; }

    for (void* player : currentPlayers) {
        if (!player || !get_main() || IsTeammate(player)) continue;

        Vector3 headPos3D = GetPlayerLocation(player) + Vector3(0, 1.5f, 0);
        Vector3 footPos3D = GetPlayerLocation(player) + Vector3(0, -0.15f, 0);

        bool onScreenHead = false;
        bool onScreenFoot = false;
        ImVec2 headScreen = world2screen_c(headPos3D, onScreenHead);
        ImVec2 footScreen = world2screen_c(footPos3D, onScreenFoot);
        if (!onScreenHead || !onScreenFoot) continue;

        float boxHeight = fabs(headScreen.y - footScreen.y);
        float boxWidth = boxHeight * 0.6f;
        if (boxHeight < 2.0f || boxHeight > 2000.0f) continue;

        Vector3 playerLoc = GetPlayerLocation(player);
        Vector3 cameraLoc = GetPlayerLocation(get_main());
        float distance = Vector3::Distance(playerLoc, cameraLoc);
        if (distance > 150.0f) continue;

        ImVec2 topLeft(footScreen.x - boxWidth / 2.0f, headScreen.y);
        ImVec2 bottomRight(footScreen.x + boxWidth / 2.0f, footScreen.y);

        ImVec2 screenTopCenter(screenWidth / 2.0f, 0.0f);
        ImVec2 boxTopCenter((topLeft.x + bottomRight.x) / 2.0f, topLeft.y);
        ImColor lineColor = (targetEnemy && targetEnemy == player && IsVisible(player)) ? ImColor(0, 255, 0) : ImColor(255, 255, 255);

        if (ESPLine) drawList->AddLine(screenTopCenter, boxTopCenter, lineColor, 1.5f);
        if (ESPBox) {
            float cornerLen = ImMin(14.0f, ImMin(boxWidth, bottomRight.y - topLeft.y) * 0.28f);
            float boxThickness = 1.4f;
            drawList->AddLine(topLeft, ImVec2(topLeft.x + cornerLen, topLeft.y), lineColor, boxThickness);
            drawList->AddLine(topLeft, ImVec2(topLeft.x, topLeft.y + cornerLen), lineColor, boxThickness);
            drawList->AddLine(ImVec2(bottomRight.x - cornerLen, topLeft.y), ImVec2(bottomRight.x, topLeft.y), lineColor, boxThickness);
            drawList->AddLine(ImVec2(bottomRight.x, topLeft.y), ImVec2(bottomRight.x, topLeft.y + cornerLen), lineColor, boxThickness);
            drawList->AddLine(ImVec2(bottomRight.x - cornerLen, bottomRight.y), bottomRight, lineColor, boxThickness);
            drawList->AddLine(ImVec2(bottomRight.x, bottomRight.y - cornerLen), bottomRight, lineColor, boxThickness);
            drawList->AddLine(ImVec2(topLeft.x, bottomRight.y - cornerLen), ImVec2(topLeft.x, bottomRight.y), lineColor, boxThickness);
            drawList->AddLine(ImVec2(topLeft.x, bottomRight.y), ImVec2(topLeft.x + cornerLen, bottomRight.y), lineColor, boxThickness);
        }

        if (get_isLiving(player)) {
            int health = get_HP(player);
            int maxhp = get_maxHP(player);

            float boxTopY = topLeft.y;
            float containerYOffset = 6.0f;
            float containerY = boxTopY - 5.0f - 10.0f - containerYOffset;
            float boxCenterX = (topLeft.x + bottomRight.x) / 2.0f;

            ImVec2 HPBarCenter(boxCenterX, containerY);
            float HPBarWidth = 70.0f;
            float HPBarHeight = 4.5f;
            float rounding = HPBarHeight / 2.0f;

            ImVec2 HPBarTopLeft(HPBarCenter.x - HPBarWidth / 2, HPBarCenter.y - HPBarHeight / 2);
            ImVec2 HPBarBottomRight = HPBarTopLeft;
            HPBarBottomRight.x += (HPBarWidth * health / maxhp);
            HPBarBottomRight.y += HPBarHeight;

            ImColor healthColor;
            if (get_IsDieing(player)) {
                healthColor = ImColor(255, 0, 0);
            } else {
                float hpFrac = (maxhp > 0) ? (float)health / (float)maxhp : 0.0f;
                if (hpFrac < 0.0f) hpFrac = 0.0f;
                if (hpFrac > 1.0f) hpFrac = 1.0f;
                healthColor = ImColor((int)((1.0f - hpFrac) * 255.0f), (int)(hpFrac * 255.0f), 0, 255);
            }

            if (ESPHealth) {
                drawList->AddRectFilled(ImVec2(HPBarCenter.x - HPBarWidth / 2, HPBarCenter.y - HPBarHeight / 2),
                                        ImVec2(HPBarCenter.x + HPBarWidth / 2, HPBarCenter.y + HPBarHeight / 2),
                                        ImColor(0, 0, 0, 110), rounding);
                drawList->AddRectFilled(HPBarTopLeft, HPBarBottomRight, healthColor, rounding);
                for (int i = 0; i < 3; ++i) {
                    float segStart = HPBarTopLeft.x + i * (HPBarWidth / 3.0f);
                    float segEnd = segStart + (HPBarWidth / 3.0f);
                    drawList->AddRect(ImVec2(segStart, HPBarTopLeft.y),
                                      ImVec2(segEnd, HPBarTopLeft.y + HPBarHeight),
                                      ImColor(0, 0, 0), rounding, ImDrawCornerFlags_All, 0.9f);
                }
            }

            if (ESPName) {
                std::string nickname = IsClientBot(player) ? "BOT" : getPlayerNickname(player);
                float fontScale = 0.40f;
                float textSizeY = ImGui::GetFontSize() * fontScale;
                ImVec2 textSize = ImGui::CalcTextSize(nickname.c_str()) * fontScale;
                float nameY = HPBarCenter.y + HPBarHeight / 2 + 3.0f;
                ImVec2 namePosition(boxCenterX - textSize.x / 2, nameY);
                ImVec2 bgMin(boxCenterX - HPBarWidth / 2, namePosition.y - 2);
                ImVec2 bgMax(boxCenterX + HPBarWidth / 2, namePosition.y + textSize.y + 3);
                float cutSize = 4.0f;

                ImVec2 points[6] = {
                    ImVec2(bgMin.x + cutSize, bgMin.y),
                    ImVec2(bgMax.x, bgMin.y),
                    ImVec2(bgMax.x, bgMax.y - cutSize),
                    ImVec2(bgMax.x - cutSize, bgMax.y),
                    ImVec2(bgMin.x, bgMax.y),
                    ImVec2(bgMin.x, bgMin.y + cutSize)
                };

                drawList->AddConvexPolyFilled(points, 6, ImColor(6, 9, 14, 255));

                ImColor lineCol = ImColor(1.0f, 0.5f, 1.0f, 1.0f);
                if (panelAccentColor) {
                    CGFloat r, g, b, a;
                    if ([panelAccentColor getRed:&r green:&g blue:&b alpha:&a]) {
                        lineCol = ImColor((float)r, (float)g, (float)b, (float)a);
                    }
                }

                drawList->AddLine(ImVec2(bgMin.x, bgMax.y), ImVec2(bgMax.x - cutSize, bgMax.y), lineCol, 1.0f);
                drawList->AddLine(ImVec2(bgMax.x - cutSize, bgMax.y), ImVec2(bgMax.x, bgMax.y - cutSize), lineCol, 1.0f);
                drawList->AddText(ImGui::GetFont(), textSizeY, namePosition, ImColor(179, 179, 179, 255), nickname.c_str());
            }

            if (ESPDistance) {
                char distanceText[32];
                sprintf(distanceText, "%.0f m", distance);
                ImVec2 distSize = ImGui::CalcTextSize(distanceText) * 0.45f;
                float distY = HPBarCenter.y - distSize.y - 2.0f;
                float distX = HPBarCenter.x - HPBarWidth / 2 + 2.0f;
                ImVec2 distPos(distX, distY);

                ImColor distColor = (distance <= 10.0f) ? ImColor(255, 0, 0) :
                                    (distance <= 20.0f) ? ImColor(255, 128, 0) :
                                    (distance <= 30.0f) ? ImColor(255, 255, 0) : ImColor(0, 255, 0);
                drawList->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.45f, distPos, distColor, distanceText);
            }

            if (ESPSkeleton) {
                Vector3 head = GetHeadPosition(player);
                Vector3 hip = GetHipPosition(player);
                Vector3 neck = head - Vector3(0, 0.15f, 0);
                Vector3 leftShoulder = GetLeftShoulderPosition(player);
                Vector3 rightShoulder = GetRightShoulderPosition(player);
                Vector3 leftHand = GetLeftHandPosition(player);
                Vector3 rightHand = GetRightHandPosition(player);
                Vector3 leftForeArm = GetLeftForeArmPosition(player);
                Vector3 rightForeArm = GetRightForeArmPosition(player);
                Vector3 leftAnkle = GetLeftAnklePosition(player);
                Vector3 rightAnkle = GetRightAnklePosition(player);
                Vector3 leftToe = GetLeftToePosition(player);
                Vector3 rightToe = GetRightToePosition(player);

                CGFloat r = 1, g = 1, b = 1, a = 1;
                if (panelAccentColor && [panelAccentColor getRed:&r green:&g blue:&b alpha:&a]) {
                }
                ImColor skeletonColor = ImColor((float)r, (float)g, (float)b, (float)a);

                ImVec2 screenHead = world2screen_i(head);
                ImVec2 screenNeck = world2screen_i(neck);
                ImVec2 screenHip = world2screen_i(hip);
                ImVec2 screenLeftShoulder = world2screen_i(leftShoulder);
                ImVec2 screenRightShoulder = world2screen_i(rightShoulder);
                ImVec2 screenLeftHand = world2screen_i(leftHand);
                ImVec2 screenRightHand = world2screen_i(rightHand);
                ImVec2 screenLeftForeArm = world2screen_i(leftForeArm);
                ImVec2 screenRightForeArm = world2screen_i(rightForeArm);
                ImVec2 screenLeftAnkle = world2screen_i(leftAnkle);
                ImVec2 screenRightAnkle = world2screen_i(rightAnkle);
                ImVec2 screenLeftToe = world2screen_i(leftToe);
                ImVec2 screenRightToe = world2screen_i(rightToe);

                drawList->AddLine(screenNeck, screenHip, skeletonColor, 1.8f);
                drawList->AddLine(screenNeck, screenLeftShoulder, skeletonColor, 1.8f);
                drawList->AddLine(screenNeck, screenRightShoulder, skeletonColor, 1.8f);
                drawList->AddLine(screenLeftShoulder, screenLeftForeArm, skeletonColor, 1.8f);
                drawList->AddLine(screenRightShoulder, screenRightForeArm, skeletonColor, 1.8f);
                drawList->AddLine(screenLeftForeArm, screenLeftHand, skeletonColor, 1.8f);
                drawList->AddLine(screenRightForeArm, screenRightHand, skeletonColor, 1.8f);
                drawList->AddLine(screenHip, screenLeftAnkle, skeletonColor, 1.8f);
                drawList->AddLine(screenHip, screenRightAnkle, skeletonColor, 1.8f);
                drawList->AddLine(screenLeftAnkle, screenLeftToe, skeletonColor, 1.8f);
                drawList->AddLine(screenRightAnkle, screenRightToe, skeletonColor, 1.8f);
            }
        }
    }

}

@interface AFUITouch : UITouch
@property (nonatomic) UITouchPhase afPhase;
@property (nonatomic) CGPoint afLocation;
@property (nonatomic, weak) UIWindow *afWindow;
@property (nonatomic, weak) UIView *afView;
@property (nonatomic) NSTimeInterval afTimestamp;
@end

@implementation AFUITouch
- (UITouchPhase)phase { return self.afPhase; }
- (NSTimeInterval)timestamp { return self.afTimestamp; }
- (CGPoint)locationInWindow:(UIView *)view { return self.afLocation; }
- (CGPoint)locationInView:(UIView *)view { return [view convertPoint:self.afLocation fromView:nil]; }
- (UIWindow *)window { return self.afWindow; }
- (UIView *)view { return self.afView; }
- (NSUInteger)tapCount { return 1; }
- (CGFloat)majorRadius { return 18; }
- (CGFloat)majorRadiusTolerance { return 18; }
- (CGFloat)minorRadius { return 18; }
@end

static UIView *AFFindGameView(UIWindow *window) {
    if (!window) return nil;
    UIView *fallbackMTK = nil;
    NSMutableArray<UIView *> *stack = [NSMutableArray arrayWithArray:window.subviews];
    while (stack.count > 0) {
        UIView *v = stack.lastObject;
        [stack removeLastObject];
        if (v != renderView) {
            NSString *cn = NSStringFromClass([v class]);
            if ([cn containsString:@"Unity"]) return v;
            if ([v isKindOfClass:[MTKView class]] && !fallbackMTK) fallbackMTK = v;
        }
        [stack addObjectsFromArray:v.subviews];
    }
    return fallbackMTK ?: window;
}

static void AFDispatchTouch(UIView *targetView, UIWindow *window, CGPoint windowPoint, UITouchPhase phase) {
    AFUITouch *touch = [[AFUITouch alloc] init];
    touch.afPhase = phase;
    touch.afLocation = windowPoint;
    touch.afWindow = window;
    touch.afView = targetView;
    touch.afTimestamp = CACurrentMediaTime();
    NSSet *set = [NSSet setWithObject:touch];
    if (phase == UITouchPhaseBegan) {
        [targetView touchesBegan:set withEvent:nil];
    } else if (phase == UITouchPhaseEnded) {
        [targetView touchesEnded:set withEvent:nil];
    }
}

// --- Screen-space aim steering (adapted from the external aimbot: smooth
// step toward the target's screen position, clamped per-frame delta).
// Instead of moving a mouse cursor we drag the camera with one persistent
// injected touch (Began once -> Moved each frame -> Ended when lock drops).
static AFUITouch *gDragTouch = nil;
static UIView *gDragView = nil;
static bool gDragActive = false;
static CGPoint gDragPos = CGPointZero;

static void DragTouchBegin(UIWindow *window, UIView *view, CGPoint p) {
    if (!window || !view) return;
    gDragTouch = [[AFUITouch alloc] init];
    gDragTouch.afPhase = UITouchPhaseBegan;
    gDragTouch.afLocation = p;
    gDragTouch.afWindow = window;
    gDragTouch.afView = view;
    gDragTouch.afTimestamp = CACurrentMediaTime();
    gDragView = view;
    gDragPos = p;
    gDragActive = true;
    [view touchesBegan:[NSSet setWithObject:gDragTouch] withEvent:nil];
}

static void DragTouchMove(CGPoint p) {
    if (!gDragActive || !gDragTouch || !gDragView) return;
    gDragTouch.afPhase = UITouchPhaseMoved;
    gDragTouch.afLocation = p;
    gDragTouch.afTimestamp = CACurrentMediaTime();
    gDragPos = p;
    [gDragView touchesMoved:[NSSet setWithObject:gDragTouch] withEvent:nil];
}

static void DragTouchEnd(void) {
    if (!gDragActive || !gDragTouch || !gDragView) { gDragActive = false; gDragTouch = nil; return; }
    gDragTouch.afPhase = UITouchPhaseEnded;
    gDragTouch.afTimestamp = CACurrentMediaTime();
    [gDragView touchesEnded:[NSSet setWithObject:gDragTouch] withEvent:nil];
    gDragTouch = nil;
    gDragActive = false;
}

void AimbotRun() {
    ImDrawList* drawList = ImGui::GetBackgroundDrawList();

    CGFloat screenWidth = [UIScreen mainScreen].bounds.size.width;
    CGFloat screenHeight = [UIScreen mainScreen].bounds.size.height;
    ImVec2 screenCenter(screenWidth / 2.0f, screenHeight / 2.0f);
    Vector2 vecScreenCenter(screenCenter.x, screenCenter.y);
    static Quaternion afSavedRot;
    static bool afSavedValid = false;
    static int afHoldFrames = 0;

    void* CurrentMatch = Curent_Match();
    if (!CurrentMatch) {
        ClearBoneHistory();
        return;
    }

    void* LocalPlayer = GetLocalPlayer(CurrentMatch);
    void* Camera = Camera_main();

    if (!LocalPlayer || !Camera) {
        targetEnemy = nullptr;
        ClearBoneHistory();
        DragTouchEnd();
        return;
    }

    std::vector<void*> currentPlayers = GetEnemies(CurrentMatch);
    if (currentPlayers.empty()) { targetEnemy = nullptr; g_wallCheckStates.clear(); DragTouchEnd(); return; }
    PruneWallCheckStates(currentPlayers);

    float closestDistance = FLT_MAX;
    void* closestEnemy = nullptr;
    float switchThreshold = 5.0f;

    if (targetEnemy && std::find(currentPlayers.begin(),currentPlayers.end(),targetEnemy)==currentPlayers.end()) targetEnemy=nullptr;
    if (targetEnemy && !ShouldIgnoreEnemy(targetEnemy) && !IsTeammate(targetEnemy)) {
        Vector3 targetPos = (AimTarget == 0) ? (GetHeadPosition(targetEnemy) + Vector3(0, 0.06f, 0)) :
                            (AimTarget == 1) ? (GetHeadPosition(targetEnemy) - Vector3(0, 0.15f, 0)) :
                                              (GetHeadPosition(targetEnemy) - Vector3(0, 0.35f, 0)); // Chest (not hip)
        if (LockVisibleOnly && IsBlockedByWall(LocalPlayer, targetEnemy, targetPos)) {
            targetEnemy = nullptr;
        } else {
            bool onScreen = false;
            ImVec2 screenPos = world2screen_c(targetPos, onScreen);
            Vector2 vecScreenPos(screenPos.x, screenPos.y);

            float dist2D = Vector2::Distance(vecScreenCenter, vecScreenPos);

            if (onScreen && dist2D <= AimbotFOV) {
                closestEnemy = targetEnemy;
                closestDistance = (AimMode == 0) ?
                    Vector3::Distance(targetPos, CameraMain(LocalPlayer)) :
                    dist2D;
            }
        }
    }

    for (void* enemy : currentPlayers) {
        if (!enemy || IsTeammate(enemy) || ShouldIgnoreEnemy(enemy)) continue;
        if (!IsTargetInPlayerView(LocalPlayer, enemy)) continue;

        Vector3 targetPos = (AimTarget == 0) ? (GetHeadPosition(enemy) + Vector3(0, 0.06f, 0)) :
                             (AimTarget == 1) ? (GetHeadPosition(enemy) - Vector3(0, 0.15f, 0)) :
                                                (GetHeadPosition(enemy) - Vector3(0, 0.35f, 0));

        bool onScreen = false;
        ImVec2 screenPos = world2screen_c(targetPos, onScreen);
        if (!onScreen) continue;

        Vector2 vecScreenPos(screenPos.x, screenPos.y);
        float dist2D = Vector2::Distance(vecScreenCenter, vecScreenPos);
        if (dist2D > AimbotFOV) continue;
        if (LockVisibleOnly && IsBlockedByWall(LocalPlayer, enemy, targetPos)) continue;

        float dist = (AimMode == 0) ?
            Vector3::Distance(targetPos, CameraMain(LocalPlayer)) :
            dist2D;

        if (dist + switchThreshold < closestDistance) {
            closestDistance = dist;
            closestEnemy = enemy;
        }
    }

    if (closestEnemy) {
        targetEnemy = closestEnemy;
        Vector3 targetPos = (AimTarget == 0) ? (GetHeadPosition(closestEnemy) + Vector3(0, 0.06f, 0)) :
                             (AimTarget == 1) ? (GetHeadPosition(closestEnemy) - Vector3(0, 0.15f, 0)) :
                                                (GetHeadPosition(closestEnemy) - Vector3(0, 0.35f, 0));

        // Bullets spawn at the weapon muzzle (right hand on the gun), not at the
        // camera (high -> belly hits) or the body centerline (right + low -> right
        // shoulder). Verified against game code: m_CurrentAimRotation is the fire
        // direction; the remaining error was purely the spawn-point offset.
        Vector3 gunOrigin = GetRightHandPosition(LocalPlayer);
        Vector3 localFeet = GetPlayerLocation(LocalPlayer);
        if (gunOrigin == Vector3::Zero() || !std::isfinite(gunOrigin.x) || !std::isfinite(gunOrigin.y) || !std::isfinite(gunOrigin.z) ||
            Vector3::Distance(gunOrigin, localFeet) > 3.0f) {
            Vector3 aimStart = OB56::call<Vector3>(Offsets::AimStartPosition, LocalPlayer);
            Vector3 headLocal = GetHeadPosition(LocalPlayer);
            if (std::isfinite(aimStart.y) && aimStart.y > 0.1f && headLocal != Vector3::Zero())
                gunOrigin = Vector3(headLocal.x, aimStart.y, headLocal.z);
            else if (headLocal != Vector3::Zero())
                gunOrigin = headLocal - Vector3(0, 0.18f, 0);
            else
                gunOrigin = localFeet + Vector3(0, 1.4f, 0);
        }
        // Empirical compensation: the bullet spawn point differs from our assumed
        // origin, so impacts land a fixed distance right/below of the aim point.
        // Shift the aim point by -error (camera-space right/up) so the bullet
        // lands exactly on the bone. Tunable live via the Aim Off X/Y sliders.
        Vector3 aimPoint = targetPos;
        if (AimOffX != 0.0f || AimOffY != 0.0f) {
            Vector3 cdir = targetPos - gunOrigin;
            if (Vector3::Magnitude(cdir) > 0.01f) {
                Vector3 cright = Vector3::Normalized(Vector3::Cross(Vector3::Up(), cdir));
                Vector3 cup = Vector3::Normalized(Vector3::Cross(cdir, cright));
                aimPoint = targetPos + cright * AimOffX + cup * AimOffY;
            }
        }
        Quaternion aimRot = GetRotationToLocation(aimPoint, 0.0f, gunOrigin);
        Quaternion currentRot = OB56::call<Quaternion>(Offsets::GetAimRotation,LocalPlayer);
        Quaternion finalRot = Quaternion::Lerp(currentRot, aimRot, AimSpeed);

        bool scoped = get_IsSighting(LocalPlayer);
        bool firing = get_IsFiring(LocalPlayer);

        if (SilentAim) {
            if (firing) afHoldFrames = 3;
            else if (afHoldFrames > 0) afHoldFrames--;
            bool silentActive = (firing || afHoldFrames > 0) && (AimWhen != 2 || scoped);
            if (silentActive) {
                if (!afSavedValid) { afSavedRot = currentRot; afSavedValid = true; }
                set_aim(LocalPlayer, finalRot);
            } else if (afSavedValid) {
                set_aim(LocalPlayer, afSavedRot);
                afSavedValid = false;
            }
        } else if (Aimbot && (AimWhen == 0 || (AimWhen == 1 && firing) || (AimWhen == 2 && scoped))) {
            set_aim(LocalPlayer, finalRot);
            afSavedValid = false;
        }

        // Screen-space steering (external-aimbot style): instead of only
        // writing the aim rotation, drag the camera toward the target's
        // screen position with a smoothed, per-frame clamped step.
        bool steerActive = Aimbot && (AimWhen == 0 || (AimWhen == 1 && firing) || (AimWhen == 2 && scoped));
        if (steerActive) {
            bool steerOnScreen = false;
            ImVec2 steerScreen = world2screen_c(targetPos, steerOnScreen);
            float errX = steerScreen.x - screenCenter.x;
            float errY = steerScreen.y - screenCenter.y;
            float errR = sqrtf(errX * errX + errY * errY);
            if (steerOnScreen && errR <= AimbotFOV && errR > 1.0f) {
                const float kSmooth = 6.0f;   // higher = slower/smoother step
                const float kMaxStep = 18.0f; // clamp per-frame drag delta (points)
                float stepX = errX / kSmooth;
                float stepY = errY / kSmooth;
                float mag = sqrtf(stepX * stepX + stepY * stepY);
                if (mag > kMaxStep && mag > 0.0001f) {
                    float sc = kMaxStep / mag;
                    stepX *= sc;
                    stepY *= sc;
                }
                UIWindow *dragWin = [UIApplication sharedApplication].keyWindow;
                UIView *dragView = AFFindGameView(dragWin);
                CGPoint anchor = CGPointMake(screenWidth * 0.65f, screenHeight * 0.35f);
                if (!gDragActive) DragTouchBegin(dragWin, dragView, anchor);
                float nx = gDragPos.x + stepX;
                float ny = gDragPos.y + stepY;
                if (std::abs(nx - anchor.x) > 80.0 || std::abs(ny - anchor.y) > 80.0) {
                    // drift limit reached: restart the drag from the anchor
                    DragTouchEnd();
                    DragTouchBegin(dragWin, dragView, anchor);
                } else {
                    DragTouchMove(CGPointMake(nx, ny));
                }
            }
        } else {
            DragTouchEnd();
        }

        if (AutoFire) {
            bool afOnScreen = false;
            ImVec2 afScreenPos = world2screen_c(targetPos, afOnScreen);
            float afDist2D = Vector2::Distance(vecScreenCenter, Vector2(afScreenPos.x, afScreenPos.y));
            bool afReady = afOnScreen && afDist2D <= AutoFireRadius && IsVisible(closestEnemy) && (AimWhen != 2 || scoped);
            static void *afTarget = nullptr;
            static CFTimeInterval afLockTime = 0;
            static CFTimeInterval afLastFire = 0;
            CFTimeInterval afNow = CACurrentMediaTime();
            if (afTarget != closestEnemy) { afTarget = closestEnemy; afLockTime = afNow; }
            if (afReady && (afNow - afLockTime) >= (AutoFireDelay / 1000.0) && (afNow - afLastFire) >= 0.18) {
                afLastFire = afNow;
                UIWindow *afWindow = [UIApplication sharedApplication].keyWindow;
                UIView *afGameView = AFFindGameView(afWindow);
                if (afWindow && afGameView) {
                    CGPoint afPoint = CGPointMake(screenWidth * AutoFirePosX / 100.0f, screenHeight * AutoFirePosY / 100.0f);
                    AFDispatchTouch(afGameView, afWindow, afPoint, UITouchPhaseBegan);
                    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.07 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
                        AFDispatchTouch(afGameView, afWindow, afPoint, UITouchPhaseEnded);
                    });
                }
            }
        }
    } else {
        targetEnemy = nullptr;
        DragTouchEnd();
        if (afSavedValid && LocalPlayer) {
            set_aim(LocalPlayer, afSavedRot);
            afSavedValid = false;
        }
    }
}

#endif