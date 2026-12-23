// Automatically generated file: DO NOT MODIFY!

foreign class AnimationControlComponent {
    foreign Play(arg0, arg1, arg2, arg3, arg4)
    foreign GetAnimationCount()
    foreign Pause()
    foreign Stop()
    foreign Resume()
    foreign CurrentAnimationTime()
    foreign SetTime(arg0)
    foreign CurrentPlayback()
    foreign CurrentAnimationIndex()
    foreign AnimationFinished()
    foreign CurrentAnimationName()
}

foreign class NameComponent {
    foreign name
    foreign name=(rhs)
}

foreign class Vec2 {
    construct new (arg0, arg1) {}

    foreign !=(rhs)
    foreign static Default()
    foreign +(rhs)
    foreign -(rhs)
    foreign divScalar(arg0)
    foreign -
    foreign *(rhs)
    foreign ==(rhs)
    foreign normalize()
    foreign length()
    foreign mulScalar(arg0)
    foreign x
    foreign x=(rhs)
    foreign y
    foreign y=(rhs)
}

foreign class PauseMenu {
    foreign settingsButton
    foreign backButton
    foreign continueButton
    foreign controlsButton
}

foreign class Physics {
    foreign ShootRay(arg0, arg1, arg2)
    foreign ShootMultipleRays(arg0, arg1, arg2, arg3, arg4)

    // Get a steering direction for an enemy based on raycasts in front of it. Returns nullopt if no raycast hit was found
    foreign LocalEnemySteering(arg0, arg1, arg2, arg3, arg4)
}

foreign class Vec3 {
    construct new (arg0, arg1, arg2) {}

    foreign !=(rhs)
    foreign static Default()
    foreign +(rhs)
    foreign -(rhs)
    foreign divScalar(arg0)
    foreign -
    foreign *(rhs)
    foreign ==(rhs)
    foreign normalize()
    foreign length()
    foreign mulScalar(arg0)
    foreign mulQuat(arg0)
    foreign mulQuatRetQuat(arg0)
    foreign x
    foreign x=(rhs)
    foreign y
    foreign y=(rhs)
    foreign z
    foreign z=(rhs)
}

foreign class Random {
    foreign static RandomPointOnUnitSphere()
    foreign static Random()
    foreign static RandomFloat()
    foreign static RandomFloatRange(arg0, arg1)
    foreign static RandomVec3()
    foreign static RandomIndex(arg0, arg1)
    foreign static RandomVec3Range(arg0, arg1)
    foreign static RandomVec3VectorRange(arg0, arg1)
}

foreign class LoadingScreen {
    foreign ShowContinuePrompt()
    foreign SetDisplayText(arg0)
    foreign SetDisplayTextColor(arg0)
    foreign HideContinuePrompt()
}

foreign class Input {
    foreign GetAnalogAction(arg0)
    foreign SetActiveActionSet(arg0)
    foreign GetMouseHidden()
    foreign GetDigitalAction(arg0)
    foreign DebugGetKey(arg0)
    foreign GetMousePosition()
    foreign SetMouseHidden(arg0)
    foreign DebugGetHeldKey(arg0)
    foreign DebugIsInputEnabled()
    foreign IsGamepadConnected()
}

foreign class Engine {
    foreign GetParticles()
    foreign LoadModel(arg0, arg1)
    foreign GetTime()
    foreign DrawDebugLine(arg0, arg1)
    foreign GetECS()
    foreign GetPhysics()
    foreign GetSteam()
    foreign GetUI()
    foreign GetGame()
    foreign GetPathfinding()
    foreign SetGunDirectionAndOrigin(arg0, arg1)
    foreign GetInput()
    foreign GetAudio()
    foreign GetRenderer()
    foreign LoadCollisions(arg0)
    foreign SetExit(arg0)
    foreign PreloadModel(arg0)
    foreign TransitionToScript(arg0)
    foreign SpawnDecal(arg0, arg1, arg2, arg3)
    foreign ResetDecals()
    foreign IsDistribution()
    foreign Fog
    foreign Fog=(rhs)
    foreign AmbientStrength
    foreign AmbientStrength=(rhs)
}

foreign class Vec4 {
    construct new (arg0, arg1, arg2, arg3) {}

    foreign !=(rhs)
    foreign static Default()
    foreign +(rhs)
    foreign -(rhs)
    foreign divScalar(arg0)
    foreign -
    foreign *(rhs)
    foreign ==(rhs)
    foreign normalize()
    foreign length()
    foreign mulScalar(arg0)
    foreign x
    foreign x=(rhs)
    foreign y
    foreign y=(rhs)
    foreign z
    foreign z=(rhs)
    foreign w
    foreign w=(rhs)
}

foreign class Quat {
    construct new (arg0, arg1, arg2, arg3) {}

    foreign !=(rhs)
    foreign static Default()
    foreign +(rhs)
    foreign -(rhs)
    foreign divScalar(arg0)
    foreign -
    foreign *(rhs)
    foreign ==(rhs)
    foreign normalize()
    foreign length()
    foreign mulScalar(arg0)
    foreign mulVec3(arg0)
    foreign mulVec3RetQuat(arg0)
    foreign w
    foreign w=(rhs)
    foreign x
    foreign x=(rhs)
    foreign y
    foreign y=(rhs)
    foreign z
    foreign z=(rhs)
}

foreign class Stat {
    foreign intValue
    foreign intValue=(rhs)
    foreign floatValue
    foreign floatValue=(rhs)
    foreign name
}

foreign class Perlin {
    foreign static new(arg0)
    foreign Noise1D(arg0)
}

foreign class MainMenu {
    foreign settingsButton
    foreign controlsButton
    foreign quitButton
    foreign playButton
}

foreign class Math {
    foreign static ToEuler(arg0)
    foreign static ToQuat(arg0)
    foreign static ToVector(arg0)
    foreign static LookAt(arg0, arg1)
    foreign static MixVec3(arg0, arg1, arg2)
    foreign static Radians(arg0)
    foreign static Dot(arg0, arg1)
    foreign static MixFloat(arg0, arg1, arg2)
    foreign static MixQuat(arg0, arg1, arg2)
    foreign static Slerp(arg0, arg1, arg2)
    foreign static Abs(arg0)
    foreign static Dot2D(arg0, arg1)
    foreign static Cross(arg0, arg1)
    foreign static Clamp(arg0, arg1, arg2)
    foreign static Max(arg0, arg1)
    foreign static Min(arg0, arg1)
    foreign static Round(arg0)
    foreign static Sin(arg0)
    foreign static Cos(arg0)
    foreign static Degrees(arg0)
    foreign static AngleAxis(arg0, arg1)
    foreign static RotateForwardVector(arg0, arg1, arg2)
    foreign static Sqrt(arg0)
    foreign static PI()
    foreign static Pow(arg0, arg1)
    foreign static TwoPI()
    foreign static RotateY(arg0, arg1)
    foreign static HalfPI()
    foreign static Distance(arg0, arg1)
    foreign static AngleAxis2D(arg0, arg1)
    foreign static Floor(arg0)
    foreign static RotateTowards(arg0, arg1, arg2)
}

foreign class Stats {
    foreign static BERSERKERS_KILLED()
    foreign static SKELETONS_KILLED()
    foreign static EYES_KILLED()
    foreign static WAVES_REACHED()
    foreign static GOLD_CURRENCY_COLLECTED()
    foreign static GOLD_NUGGETS_COLLECTED()
    foreign static SOULS_COLLECTED()
    foreign static ENEMIES_KILLED_WITH_RELIC()
    foreign static TIMES_DIED()
}

foreign class TimeModule {
    foreign SetScale(arg0)
    foreign GetDeltatime()
    foreign GetRealDeltatime()
}

foreign class Entity {
    foreign GetEnttEntity()
    foreign AddNameComponent()
    foreign AddAudioListenerTag()
    foreign HasPlayerTag()
    foreign AddLifetimeComponent()
    foreign ==(rhs)
    foreign !=(rhs)

    // Must pass a Rigidbody to this function
    foreign AddRigidbodyComponent(arg0)
    foreign AttachChild(arg0)
    foreign IsValid()
    foreign HasEnemyTag()
    foreign AddPlayerTag()
    foreign GetCameraComponent()
    foreign DetachChild(arg0)
    foreign AddEnemyTag()
    foreign RemoveEnemyTag()
    foreign GetTransformComponent()
    foreign AddTransformComponent()
    foreign GetAudioEmitterComponent()
    foreign AddAudioEmitterComponent()
    foreign GetNameComponent()
    foreign GetLifetimeComponent()
    foreign GetCheatsComponent()
    foreign RemoveRigidBodyComponent()
    foreign AddCheatsComponent()
    foreign GetAnimationControlComponent()
    foreign GetRigidbodyComponent()
    foreign GetPointLightComponent()
    foreign AddPointLightComponent()
    foreign GetDirectionalLightComponent()
    foreign RenderInForeground()
    foreign AddDirectionalLightComponent()
    foreign AddCameraComponent()
    foreign GetTransparencyComponent()
    foreign AddTransparencyComponent()
}

foreign class ECS {
    foreign NewEntity()
    foreign DestroyAllEntities()
    foreign GetChildren(arg0)

    // Returns the first entity found with the specified name
    foreign GetEntityByName(arg0)
    foreign DestroyEntity(arg0)

    // Returns a list of all the entities found with the specified name
    foreign GetEntitiesByName(arg0)
}

foreign class PointLightComponent {
    foreign color
    foreign color=(rhs)
    foreign intensity
    foreign intensity=(rhs)
    foreign range
    foreign range=(rhs)
}

foreign class RayHitInfo {
    foreign GetEntity(arg0)
    foreign normal
    foreign normal=(rhs)
    foreign position
    foreign position=(rhs)
    foreign hitFraction
    foreign hitFraction=(rhs)
}

// Handle to a currently playing FMOD event
foreign class EventInstance {
}

foreign class DirectionalLightComponent {
    foreign color
    foreign color=(rhs)
    foreign orthographicSize
    foreign orthographicSize=(rhs)
    foreign planes
    foreign planes=(rhs)
}

foreign class TransformComponent {
    foreign GetWorldTranslation()
    foreign GetWorldRotation()
    foreign GetWorldScale()
    foreign SetWorldTransform(arg0, arg1, arg2)
    foreign SetWorldRotation(arg0)
    foreign translation
    foreign translation=(rhs)
    foreign rotation
    foreign rotation=(rhs)
    foreign scale
    foreign scale=(rhs)
}

foreign class LifetimeComponent {
    foreign paused
    foreign paused=(rhs)
    foreign lifetime
    foreign lifetime=(rhs)
}

foreign class CameraComponent {
    foreign fov
    foreign fov=(rhs)
    foreign nearPlane
    foreign nearPlane=(rhs)
    foreign farPlane
    foreign farPlane=(rhs)
    foreign reversedZ
    foreign reversedZ=(rhs)
}

foreign class TransparencyComponent {
    foreign transparency
    foreign transparency=(rhs)
}

foreign class ShapeFactory {
    foreign static MakeBoxShape(arg0)
    foreign static MakeCapsuleShape(arg0, arg1)
    foreign static MakeMeshHullShape(arg0, arg1)
    foreign static MakeSphereShape(arg0)
    foreign static MakeConvexHullShape(arg0)
}

foreign class CollisionShape {
}

foreign class DigitalActionResult {
    foreign IsPressed()
    foreign IsReleased()
    foreign IsHeld()
}

foreign class Keycode {
    foreign static eUNKNOWN()
    foreign static eEXCLAIM()
    foreign static e5()
    foreign static eTAB()
    foreign static eLEFTBRACKET()
    foreign static eBACKSPACE()
    foreign static eSPACE()
    foreign static eR()
    foreign static eTILDE()
    foreign static eRETURN()
    foreign static eB()
    foreign static eGREATER()
    foreign static eA()
    foreign static eDBLAPOSTROPHE()
    foreign static e1()
    foreign static eCOMMA()
    foreign static eESCAPE()
    foreign static eHASH()
    foreign static e0()
    foreign static eDOLLAR()
    foreign static ePERCENT()
    foreign static eEQUALS()
    foreign static eAMPERSAND()
    foreign static eM()
    foreign static eSLASH()
    foreign static eC()
    foreign static eAPOSTROPHE()
    foreign static eU()
    foreign static eLEFTPAREN()
    foreign static eRIGHTPAREN()
    foreign static eASTERISK()
    foreign static ePLUS()
    foreign static eMINUS()
    foreign static eGRAVE()
    foreign static ePERIOD()
    foreign static e2()
    foreign static e3()
    foreign static eQUESTION()
    foreign static e4()
    foreign static e6()
    foreign static e7()
    foreign static e8()
    foreign static e9()
    foreign static eQ()
    foreign static eCOLON()
    foreign static eSEMICOLON()
    foreign static eS()
    foreign static eLESS()
    foreign static eAT()
    foreign static eT()
    foreign static eBACKSLASH()
    foreign static eRIGHTBRACKET()
    foreign static eE()
    foreign static eCARET()
    foreign static eUNDERSCORE()
    foreign static eD()
    foreign static eF()
    foreign static eG()
    foreign static eH()
    foreign static eI()
    foreign static eJ()
    foreign static eK()
    foreign static eL()
    foreign static eN()
    foreign static eO()
    foreign static eP()
    foreign static eV()
    foreign static eW()
    foreign static eX()
    foreign static eDELETE()
    foreign static eY()
    foreign static eZ()
    foreign static eLEFTBRACE()
    foreign static ePIPE()
    foreign static eRIGHTBRACE()
}

// Manages Audio 2D and 3D audio output and loading
foreign class Audio {

    // Checks if a specific event instance is still playing
    foreign IsEventPlaying(arg0)

    // Pass event instance, attribute name and float value
    foreign SetEventFloatAttribute(arg0, arg1, arg2)

    // Disables the lowpass DSP
    foreign DisableLowPass()

    // Plays a previously loaded sound with provided path and volume, returns a sound instance
    foreign PlaySFX(arg0, arg1)

    // Loads a FMOD audio bank internally with path provided
    foreign LoadBank(arg0)

    // Loads an audio file internally with path provided, bool is3D and bool isLooping
    foreign LoadSFX(arg0, arg1, arg2)

    // Play FMOD event once, returns an event instance
    foreign PlayEventOnce(arg0)

    // Checks if a specific sound instance is still playing
    foreign IsSFXPlaying(arg0)

    // Play FMOD event on loop, returns an event instance
    foreign PlayEventLoop(arg0)

    // Stop playing an event instance
    foreign StopEvent(arg0)

    // Stop playing a sound effect instance
    foreign StopSFX(arg0)

    // Enables the lowpass DSP
    foreign EnableLowPass()

    // Sets the playback speed of all audio using pitch
    foreign SetPlaybackSpeed(arg0)

    // Set event volume from 0.0 to 1.0
    foreign SetEventVolume(arg0, arg1)
}

foreign class Achievement {
    foreign achieved
    foreign description
    foreign name
}

foreign class AudioListenerComponent {
}

foreign class AudioEmitterComponent {

    // Add a 3D sound instance to an entity, so that it can play in 3D
    foreign AddSFX(arg0)

    // Add an event instance to an entity, so that it can play in 3D
    foreign AddEvent(arg0)
}

// Handle to a currently playing sound
foreign class SoundInstance {
}

foreign class GameOverMenu {
    foreign backButton
    foreign retryButton
}

foreign class PlaybackOptions {
    foreign static ePlaying()
    foreign static ePaused()
    foreign static eStopped()
}

foreign class BodyID {
}

foreign class SpawnEmitterFlagBits {
    foreign static eEmitOnce()
    foreign static eIsActive()
    foreign static eSetCustomPosition()
    foreign static eSetCustomVelocity()
}

foreign class Particles {
    foreign LoadEmitterPresets()
    foreign SpawnEmitter(arg0, arg1, arg2, arg3, arg4)
    foreign SpawnBurst(arg0, arg1, arg2, arg3, arg4, arg5)
}

foreign class PathNode {
    foreign center
}

foreign class PhysicsObjectLayer {
    foreign static eDEAD()
    foreign static eSTATIC()
    foreign static ePLAYER()
    foreign static eENEMY()
    foreign static ePROJECTILE()
    foreign static eCOINS()
    foreign static eINTERACTABLE()
    foreign static eNUM_OBJECT_LAYERS()
}

foreign class CheatsComponent {
    foreign noClip
    foreign noClip=(rhs)
}

foreign class Rigidbody {

    // Construct a Rigidbody by providing the Physics System, a collision shape, whether it is dynamic and if we want to allow rotation
    foreign static new(arg0, arg1, arg2, arg3)
}

foreign class UIModule {
    foreign SetSelectedElement(arg0)
}

// Must be created by passing a Rigidbody to the AddComponent function on an entity
foreign class RigidbodyComponent {
    foreign AddImpulse(arg0)
    foreign AddForce(arg0)
    foreign GetVelocity()
    foreign GetLayer()

    // void callback(WrenEntity self, WrenEntity other) -> void
    foreign OnCollisionStay(arg0)
    foreign GetPosition()
    foreign GetAngularVelocity()
    foreign SetVelocity(arg0)
    foreign SetAngularVelocity(arg0)
    foreign GetRotation()
    foreign SetGravityFactor(arg0)
    foreign SetFriction(arg0)
    foreign SetStatic()
    foreign SetTranslation(arg0)
    foreign SetRotation(arg0)
    foreign SetDynamic()
    foreign SetLayer(arg0)

    // void callback(WrenEntity self, WrenEntity other) -> void
    foreign OnCollisionEnter(arg0)
    foreign GetBodyID
}

foreign class PathfindingModule {
    foreign ToggleDebugRender()
    foreign FindPath(arg0, arg1)
    foreign SetNavigationMesh(arg0)
}

foreign class ComputedPath {
    foreign GetFollowDirection(arg0, arg1)
    foreign GetWaypoints()
    foreign Count()
    foreign ShouldGoNextWaypoint(arg0, arg1, arg2)
    foreign ClearWaypoints()
    foreign GetWaypoint(arg0)
}

foreign class Game {
    foreign GetFlashColor()
    foreign GetHUD()
    foreign GetFlashIntensity()
    foreign SetFlashColor(arg0, arg1)
    foreign GetMainMenu()
    foreign GetGameOverMenu()
    foreign GetPauseMenu()
    foreign GetLoadingScreen()
    foreign GetGameVersionVisual()

    // Returns the direction vector where to shoot to according to the aim assist
    foreign GetAimAssistDirection(arg0, arg1, arg2, arg3, arg4, arg5)
    foreign GetSettings()
    foreign SetUIMenu(arg0)
    foreign PushUIMenu(arg0)
    foreign PopUIMenu()
    foreign GetDigitalActionBindingOriginVisual(arg0)
    foreign GetAnalogActionBindingOriginVisual(arg0)
}

foreign class GameSettings {
    foreign fov
    foreign fov=(rhs)
    foreign Sensitivity
    foreign Sensitivity=(rhs)
    foreign aimSensitivity
    foreign aimSensitivity=(rhs)
    foreign aimAssist
    foreign aimAssist=(rhs)
}

foreign class BindingOriginVisual {
    foreign bindingInputName
}

foreign class UIElement {
}

foreign class TracyZone {
    construct new (arg0) {}

    foreign End()
}

foreign class UIButton {

    // void callback() -> void
    foreign OnPress(arg0)
}

foreign class UITextElement {
    foreign GetText()
    foreign SetText(arg0)
}

foreign class Achievements {
    foreign static DIE_1()
    foreign static BERSERKERS_KILLED_1()
    foreign static SKELETONS_KILLED_1()
    foreign static EYES_KILLED_1()
    foreign static SOULS_1()
    foreign static NUGGET_1()
    foreign static RELIC_1()
}

foreign class Canvas {
}

foreign class HUD {

    // Shows action binding on screen with the provided `CachedBindingOriginVisual`
    foreign ShowActionBinding(arg0)

    // Update grenade bar with value from 0 to 1
    foreign UpdateGrenadeBar(arg0)

    // Update health bar with value from 0 to 1
    foreign UpdateHealthBar(arg0)

    // Set powerup timer text color
    foreign SetPowerUpTimerTextColor(arg0)

    // Update ammo bar with a current ammo count and max
    foreign UpdateAmmoText(arg0, arg1)

    // Update multiplier number
    foreign UpdateMultiplierText(arg0)

    // Update ult bar with value from 0 to 1
    foreign UpdateUltBar(arg0)

    // Update dash bar with number of remaining charges
    foreign UpdateDashCharges(arg0)

    // Update score text with score number
    foreign UpdateScoreText(arg0)

    // Use bool to set if ultimate is ready
    foreign UpdateUltReadyText(arg0)

    // should show the hitmarker
    foreign ShowHitmarker(arg0)

    // should show the critical hitmarker
    foreign ShowHitmarkerCrit(arg0)

    // Set souls indicator opacity
    foreign SetSoulsIndicatorOpacity(arg0)

    // Plays the increment animation for the wave counter text
    foreign PlayWaveCounterIncrementAnim(arg0)

    // set the text for the wave counter in the hud
    foreign SetWaveCounterText(arg0)

    // Set the color and opacity for the specifed dash charge
    foreign SetDashChargeColor(arg0, arg1, arg2)

    // Set powerup text
    foreign SetPowerUpText(arg0)

    // Set powerup text color
    foreign SetPowerUpTextColor(arg0)

    // Get powerup text color
    foreign GetPowerUpTextColor()

    // Set powerup timer text
    foreign SetPowerUpTimerText(arg0)
    foreign SetDirectionalIndicatorRotationAndOpacity(arg0, arg1, arg2)

    // Hides the action binding visual
    foreign HideActionBinding()
}

foreign class GameVersionVisual {
    foreign Show(arg0)
}

foreign class Steam {
    foreign GetAchievement(arg0)
    foreign Unlock(arg0)
    foreign GetStat(arg0)
}


