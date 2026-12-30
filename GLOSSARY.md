# DefinEngine

The language of building and shipping games with DefinEngine — a C++ game engine and the desktop editor this effort adds to it.

## Language

**Editor**:
The desktop tool for authoring and inspecting DefinEngine scenes.
_Avoid_: IDE, tools app

**In-game UI**:
The interface a shipped game presents to its players, such as HUD and menus.
_Avoid_: game GUI

**Viewport**:
The editor panel that displays the rendered scene.
_Avoid_: preview window

**Inspector**:
The editor panel that displays and edits the selected object's properties.
_Avoid_: properties window

**Editor camera**:
The scene-independent camera the viewport renders from while editing.
_Avoid_: free camera, preview camera

**Hierarchy**:
The editor panel that displays the scene as a tree of objects.
_Avoid_: outliner
