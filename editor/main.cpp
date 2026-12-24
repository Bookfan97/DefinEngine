#include "EditorApplication.h"
#include <eng.h>

int main()
{
    EditorApplication* editor = new EditorApplication();
    eng::Engine& engine = eng::Engine::GetInstance();
    engine.SetApplication(editor);

    if (engine.Init(1600, 900))
    {
        engine.Run();
    }

    engine.Destroy();
    return 0;
}
