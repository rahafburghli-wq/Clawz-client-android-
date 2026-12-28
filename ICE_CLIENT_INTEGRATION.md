# Ice Client host integration notes

The connected Ice project builds an Android launcher based on Xelo Client. The actual Bedrock host is `com.origin.launcher.Launcher.MinecraftActivity`, a Kotlin subclass of `com.mojang.minecraftpe.MainActivity` (GameActivity). Attach Clawz there, not to the launcher home screen.

## Add the AAR

1. Build `:clawz-android:assembleRelease` from this repository.
2. Copy `clawz-android/build/outputs/aar/clawz-android-release.aar` into the host app's `app/libs/` directory.
3. Add `implementation(files("libs/clawz-android-release.aar"))` to `app/build.gradle`.

## Attach to MinecraftActivity

Add:

```kotlin
import dev.clawz.android.ClawzOverlay
```

In `MinecraftActivity.onResume()`, after `super.onResume()`:

```kotlin
ClawzOverlay.attach(this)
```

At the start of `dispatchKeyEvent`, before forwarding to the current overlay manager or game:

```kotlin
if (ClawzOverlay.handleKey(this, event.keyCode, event.action, event.repeatCount > 0)) {
    return true
}
```

In `onDestroy()`, call `ClawzOverlay.detach(this)` before superclass teardown. Keep the existing Minecraft loader, Preloader, launcher, account and licensing behavior unchanged.

## Validation required

The floating button is added to `android.R.id.content`. It must be tested on a physical device for Z-order above GameActivity's native Bedrock surface, orientation changes, activity recreation, focus and touch routing. This host integration has not yet been run on-device.

The current library detects the loaded `libminecraftpe.so` and presents the feature catalogue. It does not hook game methods, draw into RenderDragon, read game objects or alter gameplay. All module entries remain locked as `ENGINE PENDING`.
