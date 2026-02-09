# unity_inspector
## GameObject inspector for unity games built with il2cpp
## &#x26A0;&#xFE0F; UNSTABLE / UNDER DEVELOPMENT &#x26A0;&#xFE0F;

## How to build

### TL;DR
```sh
mkdir icmf_mods
cd icmf_mods
git clone https://github.com/kerrytazi/unity_inspector.git
git clone https://github.com/kerrytazi/Il2CppModFramework.git
git -C Il2CppModFramework submodule update --init --filter=blob:none
cd unity_inspector
cmake -B build
cmake --build build --config Release --parallel
```

Result dll path: `build/Release/unity_inspector.dll`.

It will also build simple dll injector: `build/Il2CppModFramework/loaders/dll_injector/Release/dll_injector.exe`

### Set up Il2CppModFramework
Follow steps in [Initial configuration](https://github.com/kerrytazi/Il2CppModFramework/tree/master?tab=readme-ov-file#initial-configuration)
