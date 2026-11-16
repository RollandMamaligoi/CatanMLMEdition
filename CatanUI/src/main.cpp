#include "app/Application.h"

#include <SDL3/SDL_main.h>

int main(int, char*[])
{
    catan::ui::Application application;
    return application.Run();
}
