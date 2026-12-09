/*
 * Finds the method larp and Darner answer the game's gamertag question with, and puts another in its place.
 *
 * Both keep their one offline user in an object (Object::new("user gamertag", &GAMERTAG_VTABLE)): a pointer to its
 * method table and its name, "user gamertag", as a pointer and a length. Darner lays it out in that order (repr(C));
 * larp's Rust compiler may put the name first. The table starts with QueryInterface, AddRef, Release (AddRef and
 * Release are the same function there: the object is static), then the gamertag method at slot 3 (0x18). The user's
 * main table has the same method again at 0x78. Every place in the program's data that holds that method's address
 * gets ours instead.
 *
 * Only the program's own image is read: the sections that aren't code, and none Windows may throw away.
 */
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>

static const char AREA[] = "user gamertag";
#define AREA_LEN (sizeof(AREA) - 1)

typedef struct { uint8_t *start, *end; int code; } part_t;

/* The image's sections that can be read; at most 32. */
static int parts(HMODULE m, part_t *out, int max)
{
    uint8_t *base = (uint8_t *)m;
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    int n = 0;
    for (int i = 0; i < nt->FileHeader.NumberOfSections && n < max; i++, s++) {
        DWORD f = s->Characteristics;
        if (!(f & IMAGE_SCN_MEM_READ) || (f & IMAGE_SCN_MEM_DISCARDABLE)) continue;
        DWORD size = s->Misc.VirtualSize ? s->Misc.VirtualSize : s->SizeOfRawData;
        out[n].start = base + s->VirtualAddress;
        out[n].end = out[n].start + size;
        out[n].code = (f & IMAGE_SCN_MEM_EXECUTE) != 0;
        n++;
    }
    return n;
}

static int in_part(const part_t *p, int n, uintptr_t a, int code, size_t room)
{
    for (int i = 0; i < n; i++)
        if (p[i].code == code && a >= (uintptr_t)p[i].start && a + room <= (uintptr_t)p[i].end) return 1;
    return 0;
}

/* A method table as the gamertag object's: AddRef = Release, both and slot 3 code, slot 3 another function. */
static uintptr_t table_method(const part_t *p, int n, uintptr_t table)
{
    if (!in_part(p, n, table, 0, 4 * sizeof(uintptr_t))) return 0;
    const uintptr_t *t = (const uintptr_t *)table;
    if (t[1] != t[2] || t[3] == t[1]) return 0;
    if (!in_part(p, n, t[1], 1, 1) || !in_part(p, n, t[3], 1, 1)) return 0;
    return t[3];
}

/* The gamertag method's address, or 0 when the program has no such object. */
static uintptr_t find_gamertag_method(HMODULE m)
{
    part_t p[32];
    int n = parts(m, p, 32);
    for (int i = 0; i < n; i++) {
        if (p[i].code) continue;
        for (uint8_t *at = p[i].start; at + AREA_LEN <= p[i].end; at++) {
            if (*at != 'u' || memcmp(at, AREA, AREA_LEN) != 0) continue;
            /* the object: a pointer to this text with its length after it */
            for (int j = 0; j < n; j++) {
                if (p[j].code) continue;
                uint8_t *first = (uint8_t *)(((uintptr_t)p[j].start + 7) & ~(uintptr_t)7);
                for (uintptr_t *q = (uintptr_t *)first; (uint8_t *)(q + 2) <= p[j].end; q++) {
                    if (q[0] != (uintptr_t)at || q[1] != AREA_LEN) continue;
                    uintptr_t got = 0;
                    if ((uint8_t *)(q - 1) >= p[j].start) got = table_method(p, n, q[-1]);  /* table, name */
                    if (!got && (uint8_t *)(q + 3) <= p[j].end) got = table_method(p, n, q[2]); /* name, table */
                    if (got) return got;
                }
            }
        }
    }
    return 0;
}

/* Puts `mine` in every place of the program's data that holds `theirs`; returns how many. */
static int replace_method(HMODULE m, uintptr_t theirs, uintptr_t mine)
{
    part_t p[32];
    int n = parts(m, p, 32), count = 0;
    for (int i = 0; i < n; i++) {
        if (p[i].code) continue;
        uint8_t *first = (uint8_t *)(((uintptr_t)p[i].start + 7) & ~(uintptr_t)7);
        for (uintptr_t *q = (uintptr_t *)first; (uint8_t *)(q + 1) <= p[i].end; q++) {
            if (*q != theirs) continue;
            DWORD old;
            if (!VirtualProtect(q, sizeof *q, PAGE_READWRITE, &old)) continue;
            InterlockedExchangePointer((PVOID volatile *)q, (PVOID)mine);
            VirtualProtect(q, sizeof *q, old, &old);
            count++;
        }
    }
    return count;
}
