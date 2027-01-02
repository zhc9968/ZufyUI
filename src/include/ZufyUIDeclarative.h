#pragma once
// ZufyUIDeclarative.h — optional header-only companion layer.
//
// The layer owns a small serializable Node/Value model, typed Var/Derived
// bindings and code export. It lowers to ordinary ZufyUI controls through
// public setters, child APIs and signals; no renderer or core header changes
// are required. UI mutations remain UI-thread affine.

#include "ZufyUI/declarative/Reactive.h"
#include "ZufyUI/declarative/Node.h"
#include "ZufyUI/declarative/Validation.h"
#include "ZufyUI/declarative/Mount.h"
#include "ZufyUI/declarative/Json.h"
#include "ZufyUI/declarative/Export.h"
#include "ZufyUI/declarative/runtime/Runtime.h"
#include "ZufyUI/declarative/runtime/LazyPages.h"
