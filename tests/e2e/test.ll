define void @main() {
main:
    %x.0 = alloca i32
    store i32 12, ptr %x.0
    %y.0 = alloca i32
    %x.0.load0 = load i32, ptr %x.0
    %__t0 = add i32 12, %x.0.load0
    store i32 %__t0, ptr %y.0
    %z.0 = alloca i8
    store i32 12, ptr %z.0
    ret void
}

define void @global_init() {
global_init:
    ret void
}

