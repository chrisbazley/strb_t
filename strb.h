// Copyright 2024 Christopher Bazley
// SPDX-License-Identifier: MIT
/**
 * @file strb.h
 * @author Christopher Bazley (chris.bazley@arm.com)
 * @see interface_design for the design rationale and usage examples.
 *
 * @copyright Copyright (c) 2024
 *
 */

#ifndef STRB_H
#define STRB_H

#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(STRB_UNPUTC) || defined(STRB_RESTORE)
#error Use STRB_HAS_UNPUTC and STRB_HAS_RESTORE instead
#endif

/**
 * Whether the interface provides the @ref strb_unputc function.
 */
#ifndef STRB_HAS_UNPUTC
#define STRB_HAS_UNPUTC 1
#endif

/**
 * Whether the interface provides the @ref strb_restore function.
 */
#ifndef STRB_HAS_RESTORE
#define STRB_HAS_RESTORE 1
#endif

/**
 * Macro used to selectively suppress static array bounds in parameter declarations.
 */
#if defined(_MSC_VER) || defined(__CC65__) ||                                                       \
    (defined(__STDC_VERSION__) && __STDC_VERSION__ < 199901L)
#define STRB_SIZE_HINT(X)
#else
#define STRB_SIZE_HINT(X) static const restrict X
#endif

#if STRB_FREESTANDING
// No library allocation
/**
 * Type capable of representing all supported character positions and buffer
 * sizes.
 */
typedef uint8_t strbsize_t;
/**
 * Macro to be used to print values of type @ref strbsize_t
 */
#define PRIstrbsize PRIu8

/**
 * Maximum string size, in characters (including null terminator).
 */
#define STRB_MAX_SIZE UINT8_MAX

#else
// Dynamically allocated character storage

/**
 * Type capable of representing all supported character positions and buffer
 * sizes.
 */
typedef uint16_t strbsize_t;

/**
 * Macro to be used to print values of type @ref strbsize_t
 */
#define PRIstrbsize PRIu16

/**
 * Maximum string size, in characters (including null terminator).
 */
#define STRB_MAX_SIZE UINT16_MAX

/**
 * Buffer size, in characters, used for the first dynamic allocation when the required
 * size is smaller.
 */
#define STRB_DFL_SIZE (256)

/**
 * Factor by which to grow the string buffer size when space is exhausted.
 */
#define STRB_GROW_FACTOR (2)

#endif

#if !defined(USE_OPTIONAL) && defined(__SDCC_VERSION_MAJOR) && \
    defined(__SDCC_VERSION_MINOR) && \
    (__SDCC_VERSION_MAJOR > 4 || \
     (__SDCC_VERSION_MAJOR == 4 && __SDCC_VERSION_MINOR >= 6))
/** Enable the _Optional qualifier. */
#define USE_OPTIONAL
#endif

/**
 * @def _Optional
 * @brief Compatibility macro for builds without the _Optional qualifier.
 *
 * The @c _Optional qualifier is used throughout this interface to clarify
 * pointer declarations. When @c USE_OPTIONAL is not defined, this macro expands
 * to nothing, allowing builds without support for the qualifier.
 *
 * SDCC supports the qualifier from version 4.6.0; @c USE_OPTIONAL is
 * defined automatically for those versions. See the
 * <a href="https://sdcc.sourceforge.net/">SDCC release notes</a>.
 *
 * For discussion and ongoing standardisation work, see the
 * <a href="https://mailmanlists.uk/mailman/listinfo/optional-study-group">_Optional
 * study group mailing list</a>.
 */
#ifndef USE_OPTIONAL
#define _Optional
#endif

/** @cond */
// The owning source may use one external symbol for both accessors on
// GNU-compatible ELF targets. A header user still receives inline definitions.
#if defined(STRB__DEFINE_CORE) && defined(NDEBUG) && defined(__GNUC__) && \
    defined(__ELF__) && !defined(__TINYC__)
#define STRB__CORE_ALIAS
#endif

// Use C99 inline linkage where supported. An extern declaration in the
// owning source file makes that translation unit supply the exported symbol.
// STRB__DEFINE_* supplies the same body there in the out-of-line fallback.
// In particular, TinyCC can give inline functions different addresses in
// different translation units.
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L && \
    !defined(__GNUC_GNU_INLINE__) && !defined(_MSC_VER) && \
    !defined(__CC65__) && !defined(__SDCC) && !defined(__TINYC__)
#define STRB__C99_INLINE 1
#define STRB__INLINE inline
#define STRB__DEFINE_CORE
#define STRB__DEFINE_MODE
#define STRB__DEFINE_ERROR
#define STRB__DEFINE_POS
#else
#define STRB__C99_INLINE 0
#define STRB__INLINE
#endif

#define STRB__F_ERR (1 << 1)
#define STRB__F_OVERWRITE (1 << 3)
/** @endcond */

/**
 * @brief Complete string buffer type.
 *
 * Members are private. Initialise with @ref STRB_INITIALIZER, implicit
 * zero-initialisation, or @ref strb_init before first use. Initialisation cannot
 * fail and allocates nothing; character storage is allocated on first output.
 * Alternatively, @ref strb_alloc and the allocating copy and formatting
 * constructors supply storage for the object. Pass its address to output functions.
 *
 * An empty initial value in caller-supplied storage can be copied independently.
 * An object in caller-supplied storage can be relocated by copying its
 * representation and abandoning the old instance;
 * do not operate on or destroy the abandoned instance. Existing pointers to
 * the old object or its characters must be discarded. Relocation does not
 * relocate a caller-supplied array, which must remain alive at its old address.
 *
 * Objects returned by allocating constructors must not be copied, relocated
 * or reinitialised. They must be used at their original addresses until passed
 * to @ref strb_destroy.
 *
 * @warning Copying does not duplicate ownership of character storage. Two
 * live copies must not be used or destroyed independently. Destroy an owning
 * destination before assigning another buffer to it.
 */
typedef struct strb_t {
    /** @privatesection */
    struct {
        char empty_char;
#if STRB_HAS_UNPUTC
        char unputc_char;
#endif
#if STRB_HAS_RESTORE
        char restore_char;
#endif
        char flags;
        strbsize_t size, len, pos;
        _Optional char *buf;
    } p;
} strb_t;

/**
 * @deprecated Use @ref strb_t for caller-supplied buffer state.
 */
typedef strb_t strbstate_t;

/** @cond */
#if STRB_HAS_UNPUTC && STRB_HAS_RESTORE
#define STRB__SAVED_INIT 0, 0,
#elif STRB_HAS_UNPUTC || STRB_HAS_RESTORE
#define STRB__SAVED_INIT 0,
#else
#define STRB__SAVED_INIT
#endif
/** @endcond */

/**
 * @brief Initialise an empty string buffer with an allocation hint.
 *
 * @param n Hint for the initial character capacity, excluding the terminator;
 *          0 selects the default. Must be an integer constant expression.
 *
 * Initialisation cannot fail and allocates nothing. The hint is used when
 * character storage is first allocated. Implicit zero-initialisation provides
 * an empty buffer with the default allocation hint. A freestanding build
 * does not allocate character storage and ignores the hint.
 * @see strb_init
 */
#if STRB_FREESTANDING
#define STRB_INITIALIZER(n) {{0}}
#else
#define STRB_INITIALIZER(n) \
    {{0, STRB__SAVED_INIT 0, \
      (strbsize_t)((size_t)(n) >= STRB_MAX_SIZE ? STRB_MAX_SIZE : (size_t)(n) + 1u), \
      0, 0, NULL}}
#endif

/**
 * @brief Create a string buffer object for managing an external character array
 *
 * Initialises the given string buffer object and returns its address.
 *
 * A null character is written as the first character of @p buf.
 * The initial string length is 0. This function cannot fail.
 *
 * The effects of strb_... functions on an external array are always immediately
 * visible and the string therein is always null terminated. Operations on the
 * string buffer can use the whole of the external array but never allocate any
 * extra storage.
 *
 * @note For a whole array, @ref STRB_USE derives its extent.
 * @ref STRB_TMP_USE also supplies state that lasts until the enclosing block ends.
 * To declare both the state and a fixed-capacity array, use @ref STRB_DECL_FIXED.
 *
 * @param[out] sb   String buffer object.
 * @param      size  Number of elements in the array to be used instead of an
 *                   internal buffer, including space for the terminating null
 *                   character. Must not be 0.
 * @param[out] buf   The array to be used instead of an internal buffer.
 *
 * @pre The caller supplies storage for @p sb. Any character storage owned by
 * a previous value of @p sb has been released.
 * @return Address of the created string buffer object.
 * @post The given @p buf contains an empty string.
 * @post Before the created string buffer object is first used, the caller may
 *       modify elements of the array designated by @p buf, provided its first
 *       character remains a null character. Such modifications do not
 *       invalidate the created object.
 * @post No cleanup is required when the string buffer object is no longer used.
 * @post @ref strb_tell and @ref strb_len return 0.
 * @post A call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post A call to @ref strb_unputc will fail until a character has been put
 *       into the buffer.
 * @post A call to @ref strb_error will return false until an error occurs.
 *
 * @warning The created string buffer object becomes invalid if the storage for
 *       @p sb or @p buf is deallocated.
 * @warning Reinitialising @p sb invalidates previously obtained pointers to
 *       the managed characters.
 */
strb_t *strb_use(strb_t *restrict sb, size_t size,
                 char buf[STRB_SIZE_HINT(size)]);

/**
 * @brief Call @ref strb_use with the extent of a character array.
 *
 * @param sb Pointer to the object supplied to @ref strb_use.
 * @param buf Modifiable character array to adopt, not a pointer. Its extent
 *            is obtained with @c sizeof.
 * @see @ref strb_use
 */
#define STRB_USE(sb, buf) \
    strb_use((sb), sizeof(buf), (buf))

/**
 * @brief Call @ref strb_use with unnamed state local to the enclosing block.
 *
 * @param buf Modifiable character array to adopt, not a pointer. Its extent
 *            is obtained with @c sizeof.
 *
 * Re-evaluating the same invocation of this macro reuses its state.
 * @see @ref design_state
 *
 * @warning The returned handle becomes invalid when the enclosing block ends.
 * Do not return it to a caller or retain it for use beyond that block.
 */
#define STRB_TMP_USE(buf) \
    STRB_USE((&(strb_t)STRB_INITIALIZER(0)), (buf))

/**
 * @brief Declare an empty fixed-capacity string buffer local to the enclosing
 * block.
 *
 * Declares @p name as a constant pointer to a buffer constructed by @ref
 * strb_use, with local state and a character array declared without an
 * initialiser. This macro expands to declarations, not an expression.
 *
 * @param name Identifier to declare as a @c strb_t pointer that cannot be
 *             reassigned.
 * @param n Maximum string length, excluding the terminating null character.
 *          Must be an integer constant expression from 0 to STRB_MAX_SIZE - 1.
 *
 * Construction cannot fail. The buffer cannot grow beyond @p n characters and
 * requires no call to @ref strb_destroy.
 * @see @ref design_state
 *
 * @warning The handle becomes invalid when the enclosing block ends.
 * Do not return it to a caller or retain it for use beyond that block.
 */
#define STRB_DECL_FIXED(name, n) \
    char strb__##name##_buf[(n) + 1]; \
    strb_t strb__##name##_state; \
    strb_t *const name = strb_use(&strb__##name##_state, \
        sizeof strb__##name##_buf, strb__##name##_buf)

/**
 * @brief Create a string buffer object by reusing an external character array
 *
 * Initialises the given string buffer object and returns its address.
 *
 * The @p buf array should contain at least one null character within the first
 * @p size characters, whose position is the initial string length. Any
 * following characters are ignored. If no null character is found within the
 * first @p size characters (or the maximum supported size, if less), a null
 * character is written as the first character of @p buf. The initial string
 * length is then 0 and the error indicator is set. This function cannot fail.
 *
 * The effects of strb_... functions on an external array are always immediately
 * visible and the string therein is always null terminated. Operations on the
 * string buffer can use the supported extent of the external array but never
 * allocate any extra storage.
 *
 * @note For a whole array, @ref STRB_REUSE derives its extent.
 * @ref STRB_TMP_REUSE also supplies state that lasts until the enclosing block ends.
 *
 * @param[out]    sb   String buffer object.
 * @param         size  Number of elements in the array to be used instead of an
 *                      internal buffer, including space for the terminating null
 *                      character. Must not be 0.
 * @param[in,out] buf   The array to be used instead of an internal buffer.
 *
 * @pre The caller supplies storage for @p sb. Any character storage owned by
 * a previous value of @p sb has been released.
 * @return Address of the created string buffer object.
 * @post The given @p buf contains an empty string if no null character was found
 *       within the supported extent; otherwise, its contents are unchanged.
 * @post No cleanup is required when the string buffer object is no longer used.
 * @post @ref strb_tell and @ref strb_len return the reused string length.
 * @post A call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post The last character of the reused string (if any) can be
 *       removed by @ref strb_unputc.
 * @post Initially, @ref strb_error returns true if no null character was found
 *       within the supported extent, otherwise false.
 *
 * @warning The created string buffer object becomes invalid if the storage for
 *       @p sb or @p buf is deallocated.
 * @warning Reinitialising @p sb invalidates previously obtained pointers to
 *       the managed characters.
 */
strb_t *strb_reuse(strb_t *restrict sb, size_t size,
                             char buf[STRB_SIZE_HINT(size)]);

/**
 * @brief Call @ref strb_reuse with the extent of a character array.
 *
 * @param sb Pointer to the object supplied to @ref strb_reuse.
 * @param buf Modifiable character array to adopt, not a pointer. Its extent
 *            is obtained with @c sizeof.
 * @see @ref strb_reuse
 */
#define STRB_REUSE(sb, buf) \
    strb_reuse((sb), sizeof(buf), (buf))

/**
 * @brief Call @ref strb_reuse with unnamed state local to the enclosing block.
 *
 * @param buf Modifiable character array to adopt, not a pointer. Its extent
 *            is obtained with @c sizeof.
 *
 * Re-evaluating the same invocation of this macro reuses its state.
 * @see @ref design_state
 *
 * @warning The returned handle becomes invalid when the enclosing block ends.
 * Do not return it to a caller or retain it for use beyond that block.
 */
#define STRB_TMP_REUSE(buf) \
    STRB_REUSE((&(strb_t)STRB_INITIALIZER(0)), (buf))

#if !STRB_FREESTANDING
/**
 * @brief Create a string buffer object with internal storage
 *
 * Initialises the given string buffer object and returns its address.
 *
 * The initial string length is 0. This function cannot fail.
 * This function does not allocate storage. Subsequent operations on the string
 * buffer may allocate or free extra storage, if supported by the implementation.
 *
 * @note @ref STRB_INITIALIZER supplies an allocation hint in a declaration.
 * If the object need only last until the enclosing block ends,
 * @ref STRB_DECL_ALLOC supplies it and declares the buffer handle.
 *
 * @param[out] sb   String buffer object.
 * @param n  A hint about the number of elements to allocate for an internal
 *           character array, excluding the terminating null character
 *           (where 0 means default size). The hint is used when character
 *           storage is first allocated.
 *
 * @pre The caller supplies storage for @p sb. Any character storage owned by
 * a previous value of @p sb has been released.
 * @return Address of the created string buffer object.
 * @post The user is responsible for calling @ref strb_destroy to release any
 * library-owned character storage before the storage for @p sb is deallocated
 * or reused. The object must be initialised again before use after destruction.
 * @post @ref strb_tell and @ref strb_len return 0.
 * @post A call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post A call to @ref strb_unputc will fail until a character has been put
 *       into the buffer.
 * @post A call to @ref strb_error will return false until an error occurs.
 *
 * @warning The created string buffer object becomes invalid if the storage for @p
 * sb is deallocated.
 * @warning Reinitialising @p sb invalidates previously obtained pointers to
 *       the managed characters.
 */
strb_t *strb_init(strb_t *sb, size_t n);

/**
 * @deprecated Original name of strb_init.
 */
#define strb_make(sb, n) strb_init(sb, n)

/**
 * @brief Declare a string buffer with local state and library-allocated
 * character storage.
 *
 * Declares @p name as a constant pointer to a buffer constructed by @ref
 * strb_init. Construction cannot fail and allocates nothing; subsequent output
 * may allocate character storage. Call @ref strb_destroy on @p name before leaving
 * the block, including after output failure.
 *
 * @param name Identifier to declare as a @c strb_t pointer that cannot be
 *             reassigned.
 * @param n Initial size hint, with the same meaning as for @ref strb_init.
 *
 * @see @ref design_state
 *
 * @warning The handle becomes invalid when the enclosing block ends.
 * Do not return it to a caller or retain it for use beyond that block.
 */
#define STRB_DECL_ALLOC(name, n) \
    strb_t strb__##name##_state; \
    strb_t *const name = strb_init(&strb__##name##_state, (n))

#endif // !STRB_FREESTANDING

#if !STRB_FREESTANDING
/**
 * @brief Create a string buffer object with internal storage
 *
 * Allocates storage for a string buffer object, initialises it, and returns its
 * address. If storage allocation fails, a null pointer is returned.
 *
 * The initial string length is 0. This function does not necessarily allocate
 * storage for a string immediately, providing that all other functions operate
 * as if it had been allocated. Subsequent operations on the string buffer may
 * allocate or free extra storage, if supported by the implementation.
 *
 * @note If the buffer need not outlive the enclosing block,
 * @ref STRB_DECL_ALLOC avoids allocating state and cannot fail during
 * construction. Its character storage must still be released with @ref strb_destroy.
 *
 * @param n  A hint about the number of elements to allocate for an internal
 *           character array, excluding the terminating null character
 *           (where 0 means default size).
 *
 * @return Address of the created string buffer object, or a null pointer on
 * failure.
 * @post The user is responsible for calling @ref strb_destroy to free the string
 * buffer object.
 * @post If successful, @ref strb_tell and @ref strb_len return 0.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post If successful, a call to @ref strb_error will return false until an
 * error occurs.
 *
 * @warning The returned object must not be copied, relocated or reinitialised.
 * Use it at its original address until passing it to @ref strb_destroy.
 */
_Optional strb_t *strb_alloc(size_t n);

/**
 * @brief Create a string buffer object with internal storage by duplicating a
 * string
 *
 * Allocates storage for a string buffer object, initialises it, and returns its
 * address. If storage allocation fails, a null pointer is returned.
 *
 * Copies the given string into internal storage, including its null terminator.
 * Subsequent operations on the string buffer may automatically allocate or free
 * extra storage, if supported by the implementation.
 *
 * @param[in] str  A string to be copied as the initial content of the buffer.
 *
 * @return Address of the created string buffer object, or a null pointer on
 * failure.
 * @post The user is responsible for calling @ref strb_destroy to free the string
 * buffer object.
 * @post If successful, @ref strb_tell and @ref strb_len return the number of
 * characters copied.
 * @post If successful, the last character copied (if any) can be removed by
 * @ref strb_unputc.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post If successful, a call to @ref strb_error will return false until an
 * error occurs.
 *
 * @warning The returned object must not be copied, relocated or reinitialised.
 * Use it at its original address until passing it to @ref strb_destroy.
 */
_Optional strb_t *strb_dup(const char *str);

/**
 * @brief Create a string buffer object with internal storage by duplicating a
 * sequence of characters
 *
 * Allocates storage for a string buffer object, initialises it, and returns its
 * address. If storage allocation fails, a null pointer is returned.
 *
 * Copies up to @p n characters from the array designated by @p str into
 * internal storage, then appends a null terminator. A null character and any
 * characters following it are not copied. Subsequent operations on the string
 * buffer may automatically allocate or free extra storage, if supported by the
 * implementation.
 *
 * @param[in] str   An array of characters to be copied as the initial content
 * of the buffer.
 * @param     n     Maximum number of characters to copy from @p str.
 *
 * @return Address of the created string buffer object, or a null pointer on
 * failure.
 * @post The user is responsible for calling @ref strb_destroy to free the string
 * buffer object.
 * @post If successful, @ref strb_tell and @ref strb_len return the number of
 * characters copied.
 * @post If successful, the last character copied (if any) can be removed by
 * @ref strb_unputc.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post If successful, a call to @ref strb_error will return false until an
 * error occurs.
 *
 * @warning The returned object must not be copied, relocated or reinitialised.
 * Use it at its original address until passing it to @ref strb_destroy.
 */
_Optional strb_t *strb_ndup(const char *str, size_t n);

/**
 * @brief Create a string buffer object with internal storage by parsing a
 * format string.
 *
 * Allocates storage for a string buffer object, initialises it, and returns its
 * address. If storage allocation fails, a null pointer is returned.
 *
 * The @p format parameter specifies how to convert subsequent arguments to
 * generate a string, which forms the initial content of the buffer. Subsequent
 * operations on the buffer may automatically allocate or free extra storage, if
 * supported by the implementation.
 *
 * @param[in] format   Specifies how to convert subsequent arguments to generate
 * a string.
 * @param     ...      Arguments to be substituted into the generated string.
 *
 * @return Address of the created string buffer object, or a null pointer on
 * failure.
 * @post The user is responsible for calling @ref strb_destroy to free the string
 * buffer object.
 * @post If successful, @ref strb_tell and @ref strb_len return the number of
 * characters generated.
 * @post If successful, the last character generated (if any) can be removed by
 * @ref strb_unputc.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post If successful, a call to @ref strb_error will return false until an
 * error occurs.
 *
 * @warning The returned object must not be copied, relocated or reinitialised.
 * Use it at its original address until passing it to @ref strb_destroy.
 */
_Optional strb_t *strb_aprintf(const char *restrict format, ...);

/**
 * @brief Create a string buffer object with internal storage by parsing a
 * format string.
 *
 * Allocates storage for a string buffer object, initialises it, and returns its
 * address. If storage allocation fails, a null pointer is returned.
 *
 * The @p format parameter specifies how to convert subsequent arguments to
 * generate a string, which forms the initial content of the buffer. Subsequent
 * operations on the buffer may automatically allocate or free extra storage, if
 * supported by the implementation.
 *
 * @param[in] format   Specifies how to convert subsequent arguments to generate
 * a string.
 * @param     args     Variable argument list to be substituted into the
 * generated string.
 *
 * @return Address of the created string buffer object, or a null pointer on
 * failure.
 * @post The user is responsible for calling @ref strb_destroy to free the string
 * buffer object.
 * @post If successful, @ref strb_tell and @ref strb_len return the number of
 * characters generated.
 * @post If successful, the last character generated (if any) can be removed by
 * @ref strb_unputc.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post If successful, a call to @ref strb_error will return false until an
 * error occurs.
 *
 * @warning The returned object must not be copied, relocated or reinitialised.
 * Use it at its original address until passing it to @ref strb_destroy.
 */
_Optional strb_t *strb_vaprintf(const char *restrict format, va_list args);

/**
 * @brief Destroy a string buffer object.
 *
 * The associated buffer is also automatically freed, except in the case where
 * its address was passed as a parameter to @ref strb_init, @ref strb_use or
 * @ref strb_reuse.
 * This must be enforced because storage allocation is abstracted. To pass an
 * internally allocated string to code that needs to take ownership of it, it
 * must first be copied (e.g., using @c strdup).
 *
 * Caller-supplied storage for the string buffer object is never freed and may
 * subsequently be used to construct another buffer.
 *
 * May be called with a null pointer, in which case this function has no effect.
 *
 * @param[in] sb  String buffer to destroy, or a null pointer.
 * @pre @p sb is null or points to an initialised string buffer object.
 * @post The string buffer object is invalid for use with any function.
 * Caller-supplied object storage may be initialised again before use.
 */
void strb_destroy(_Optional strb_t *sb);

/**
 * @deprecated Original name of strb_destroy.
 */
#define strb_free strb_destroy
#endif

/**
 * @brief Get read-only access to the underlying character array.
 *
 * Provides the same access as @ref strb_ptr, returning a pointer to constant
 * characters. The C11 @ref strb_ptr macro selects this
 * function automatically for an argument of type @c const @c strb_t*.
 *
 * @param[in] sb  String buffer.
 * @return Address of the character stored at position 0 in the string buffer.
 * @pre @p sb points to an initialised string buffer.
 * @post The returned pointer is valid until the next call to a strb_...
 *       function.
 * @see strb_ptr
 */
#ifdef STRB__DEFINE_CORE
STRB__INLINE const char *strb_cptr(strb_t const *sb)
{
    // The empty fallback belongs to the current instance, even after relocation.
    if (sb->p.buf) {
        return &*sb->p.buf;
    }
    return &sb->p.empty_char;
}
#else
const char *strb_cptr(strb_t const *sb);
#endif

/**
 * @brief Get a pointer to the character array underlying a string buffer.
 *
 * The returned pointer designates a null-terminated string, provided the caller
 * has preserved termination when modifying the array. In particular, complete
 * any boundary repair required by @ref strb_write before treating it as a string.
 * Functions such as @c strtok may replace existing characters with nulls without
 * changing the recorded length or editing position.
 *
 * In C11 and later, a function-like macro also permits @c strb_ptr(sb) when
 * @p sb has type @c const @c strb_t*. For a @c strb_t* argument it calls the
 * mutable accessor and returns @c char*; for a @c const @c strb_t* argument it
 * calls @ref strb_cptr and returns @c const @c char*. The argument is evaluated
 * once. Before C11, use @ref strb_cptr explicitly for a constant string buffer.
 *
 * @param[in] sb  String buffer.
 * @return Address of the character stored at position 0 in the string buffer.
 * @pre @p sb points to an initialised string buffer.
 * @post The returned pointer is valid until the next call to a strb_...
 *       function.
 */
#if defined(STRB__DEFINE_CORE) && !defined(STRB__CORE_ALIAS)
STRB__INLINE char *strb_ptr(strb_t *sb)
{
    // A mutable buffer provides mutable character storage, including its
    // per-object empty fallback. Share the address calculation with strb_cptr.
    return (char *)strb_cptr(sb);
}
#else
char *strb_ptr(strb_t *sb);
#endif

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define strb_ptr(sb)                                                           \
    _Generic(sb, strb_t *: strb_ptr, const strb_t *: strb_cptr)(sb)
#endif

/**
 * @brief Get the number of characters stored in a string buffer.
 *
 * A null character may appear anywhere in string buffer, since it is easy to
 * insert one by calling @c strb_putf(sb, "%c", 0). It would be hard to prevent
 * such misuse. Consequently, @c strb_len(sb) and @c strlen(strb_ptr(sb)) can
 * return different results. The returned length is never less than, but may be
 * greater than, the true string length.
 *
 * @param[in] sb  String buffer.
 * @return Number of characters stored in the string buffer.
 * @pre @p sb points to an initialised string buffer.
 */
#ifdef STRB__DEFINE_CORE
STRB__INLINE size_t strb_len(strb_t const *sb)
{
    return sb->p.len;
}
#else
size_t strb_len(strb_t const *sb);
#endif

/**
 * @brief Editing mode.
 */
enum {
    /**
     * Insertion moves characters upward and lengthens the string.
     * Deletion in insertion mode moves characters downward and shortens the
     * string.
     */
    strb_insert,
    /**
     * Overwrite characters at the current position and lengthen the string only
     * as necessary (at the end). Deletion in overwrite mode merely repositions
     * the next operation.
     */
    strb_overwrite
};

/**
 * @brief Set the editing mode of a string buffer.
 *
 * Instead of providing variants of every function to insert or overwrite
 * characters, this behaviour is controlled by a mode stored in the string
 * buffer object. The initial mode is @ref strb_insert.
 *
 * Changing the mode can fail if the requested mode is not supported by the
 * library, in which case the current mode is unchanged. Any value returned by
 * @ref strb_getmode is accepted by @ref strb_setmode.
 *
 * @param[in,out] sb  String buffer.
 * @param         mode New mode.
 * @return Previous editing mode if successful, otherwise @c EOF.
 *         The previous mode may be passed back to restore it.
 * @pre @p sb points to an initialised string buffer.
 * @post Alters the behaviour of @ref strb_putc, @ref strb_unputc, @ref
 * strb_puts, @ref strb_nputs,
 *       @ref strb_vputf, @ref strb_putf, @ref strb_write and @ref strb_delto.
 * @post If successful, a call to @ref strb_unputc will fail until a character
 * has been put into the buffer.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_setmode(strb_t *sb, int mode);

/**
 * @brief Get the editing mode of a string buffer.
 *
 * @param[in] sb  String buffer.
 * @return Current editing mode.
 * @pre @p sb points to an initialised string buffer.
 * @post The returned value may be passed to @ref strb_setmode.
 */
#ifdef STRB__DEFINE_MODE
STRB__INLINE int strb_getmode(const strb_t *sb)
{
    return (sb->p.flags & STRB__F_OVERWRITE) ? strb_overwrite : strb_insert;
}
#else
int strb_getmode(const strb_t *sb);
#endif

/**
 * @brief Set the editing position of a string buffer.
 *
 * Instead of passing a position parameter to every function, an internal
 * position indicator is stored in the string buffer object. The initial
 * position is the end of the string. It is updated by operations on the string.
 *
 * Every position from zero through the current length returned by @ref
 * strb_len is supported. Positions beyond that length may also be supported.
 * Seeking does not allocate storage or set the error indicator. If @p pos is
 * unsupported, @ref strb_tell returns @c SIZE_MAX and subsequent positioned
 * output fails, even with a count of zero. A seek to a supported position
 * establishes that position again; it does not clear an earlier error.
 * Unsupported positions need not be distinguished from one another.
 *
 * Passing a position greater than the string buffer length is allowed and does
 * not change the length. If characters are later written beyond the end of the
 * string, then the length will be updated. The initial value of any intervening
 * characters will be 0.
 *
 * @param[in,out] sb   String buffer.
 * @param         pos  New position, in characters.
 * @return Previous editing position, as returned by @ref strb_tell before
 *         the call, or @c SIZE_MAX if it was unsupported. The returned value
 *         may be passed back to restore that position. This is not an error
 *         indication for the new position.
 * @pre @p sb points to an initialised string buffer.
 * @post Alters the behaviour of @ref strb_putc, @ref strb_unputc, @ref
 * strb_puts, @ref strb_nputs,
 *       @ref strb_vputf, @ref strb_putf, @ref strb_write and @ref strb_delto.
 * @post A call to @ref strb_unputc will fail until a character has been put
 * into the buffer.
 * @post A call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 */
size_t strb_seek(strb_t *sb, size_t pos);

/**
 * @brief Get the editing position of a string buffer.
 *
 * @param[in] sb  String buffer.
 * @return Current editing position, or @c SIZE_MAX if it is unsupported.
 * @pre @p sb points to an initialised string buffer.
 * @post The returned value may be passed to @ref strb_seek.
 */
#ifdef STRB__DEFINE_POS
STRB__INLINE size_t strb_tell(strb_t const *sb)
{
#ifdef STRB__TRACE_POSITION
    STRB__TRACE_POSITION(sb);
#endif
    return sb->p.pos == STRB_MAX_SIZE ? SIZE_MAX : sb->p.pos;
}
#else
size_t strb_tell(strb_t const *sb);
#endif

/**
 * @brief Put a character into a string buffer.
 *
 * Copies one character into the buffer at the current position and increments
 * the position indicator. If the mode is @ref strb_insert, then characters at
 * the current position are first moved upward to make space; otherwise, no
 * characters are moved. Additional storage is allocated if permitted and
 * necessary. Space is prepared as if by calling @ref strb_write with a count of one.
 *
 * @param[in,out] sb  String buffer.
 * @param         c   Character to put.
 * @pre @p sb points to an initialised string buffer.
 * @return If successful, the character written, otherwise EOF.
 * @post If successful, the position indicator was incremented and the string
 * length was updated as described by @ref strb_write.
 * @post If successful, the character written can be removed by @ref
 * strb_unputc.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_putc(strb_t *sb, int c);

/**
 * @brief Put a character into a string buffer multiple times.
 *
 * Prepares space as if by calling @ref strb_write with a count of @p n, then fills it
 * with the given value of @p c converted to @c unsigned @c char. This includes
 * preparing space when @p n is zero.
 *
 * @param[in,out] sb  String buffer.
 * @param         c   Character to put.
 * @param         n   The number of times to copy the specified character into
 * the buffer.
 * @return If successful, the character written, otherwise EOF.
 * @pre @p sb points to an initialised string buffer.
 * @post If successful, the position indicator has advanced by @p n characters
 * and the string length was updated as described by @ref strb_write.
 * @post If successful and at least one character was written, the last
 * character written can be removed by @ref strb_unputc. If no characters were
 * written, any previously available @ref strb_unputc is preserved.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_nputc(strb_t *sb, int c, size_t n);

#if STRB_HAS_UNPUTC
/**
 * @brief Undo the last put character operation.
 *
 * Restores one character behind the current position and decrements the
 * position indicator. If the mode is @ref strb_insert, then any characters in
 * the buffer at the former position are moved downward to the new position;
 * otherwise, no characters are moved. This function may substitute a smaller
 * buffer at the implementer's discretion.
 *
 * A call to a function that deletes characters or sets the position/mode will
 * discard any restorable characters in the string buffer object. Only one
 * character is guaranteed to be restorable, regardless of mode. If this
 * function is called too many times without an intervening write, then it may
 * fail.
 *
 * @param[in,out] sb  String buffer.
 * @return If successful, the character removed, otherwise EOF.
 * @pre @p sb points to an initialised string buffer.
 * @post If successful, the restored character cannot be restored again.
 * @post If successful, the position indicator was decremented.
 * @post If successful in @ref strb_insert mode, the string length was
 * decremented.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_unputc(strb_t *sb);
#endif

/**
 * @brief Put a string into a string buffer.
 *
 * Prepares space as if by calling @ref strb_write for the length of @p str, then copies
 * its characters into that space. The terminating null is not copied. An empty
 * string still prepares space with a count of zero.
 *
 * @param[in,out] sb   String buffer.
 * @param[in]     str  A string to be copied into the buffer.
 * @return Zero if successful, otherwise EOF.
 *         (This is stricter than @c fputs, which returns only 'a nonnegative
 * value' if successful.)
 * @pre @p sb points to an initialised string buffer.
 * @pre  @p str is not derived from the result of calling @ref strb_cptr or
 *       @ref strb_ptr on the same @p sb; see @ref design_aliasing.
 * @post If successful, the position indicator has advanced by the length of the
 * given @p str and the string length was updated as described by
 * @ref strb_write.
 * @post If successful and at least one character was copied, the last
 * character copied can be removed by @ref strb_unputc. If no characters were
 * copied, any previously available @ref strb_unputc is preserved.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_puts(strb_t *restrict sb, const char *restrict str);

/**
 * @brief Put a sequence of characters into a string buffer.
 *
 * Copies up to @p n characters from the array designated by @p str into the
 * buffer at the current position, preparing space as if by calling @ref strb_write for
 * the number of characters to copy. A null character and any characters
 * following it are not copied. Space is prepared even if that count is zero.
 *
 * @param[in,out] sb   String buffer.
 * @param[in]     str  A string to be copied into the buffer.
 * @param         n     Maximum number of characters to copy from @p str.
 * @return Zero if successful, otherwise EOF.
 *         (This is stricter than @c fputs, which returns only 'a nonnegative
 * value' if successful.)
 * @pre @p sb points to an initialised string buffer.
 * @pre  @p str is not derived from the result of calling @ref strb_cptr or
 *       @ref strb_ptr on the same @p sb; see @ref design_aliasing.
 * @post If successful, the position indicator has advanced by the number of
 * characters copied and the string length was updated as described by
 * @ref strb_write.
 * @post If successful and at least one character was copied, the last
 * character copied can be removed by @ref strb_unputc. If no characters were
 * copied, any previously available @ref strb_unputc is preserved.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_nputs(strb_t *restrict sb, const char *restrict str, size_t n);

#if !STRB_FREESTANDING
/**
 * @brief Put a generated string into a string buffer.
 *
 * Generates characters under control of @p format, which are written into
 * space prepared as if by calling @ref strb_write for the number of characters generated,
 * excluding the terminating null. Space is prepared even if that count is
 * zero. The character following the output is preserved.
 *
 * @param[in,out] sb       String buffer.
 * @param[in]     format   Specifies how to convert subsequent arguments to
 * generate a string.
 * @param         args     Variable argument list to be substituted into the
 * generated string.
 * @return Zero if successful, otherwise EOF.
 *         (This differs from @c fprintf, which returns 'the number of
 * characters transmitted, or a negative value'.)
 * @pre @p sb points to an initialised string buffer.
 * @pre  @p format and any pointers to strings read through format arguments
 *       are not derived from the result of calling @ref strb_cptr or
 *       @ref strb_ptr on the same @p sb; see @ref design_aliasing.
 * @post If successful, the position indicator has advanced by the number of
 * characters generated and the string length was updated as described by
 * @ref strb_write.
 * @post If successful and at least one character was written, the last
 * character written can be removed by @ref strb_unputc. If no characters were
 * written, any previously available @ref strb_unputc is preserved.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_vputf(strb_t *restrict sb, const char *restrict format, va_list args);

/**
 * @brief Put a generated string into a string buffer.
 *
 * Generates characters under control of @p format, which are written into
 * space prepared as if by calling @ref strb_write for the number of characters generated,
 * excluding the terminating null. Space is prepared even if that count is
 * zero. The character following the output is preserved.
 *
 * @param[in,out] sb       String buffer.
 * @param[in]     format   Specifies how to convert subsequent arguments to
 * generate a string.
 * @param         ...      Arguments to be substituted into the generated
 * string.
 * @return Zero if successful, otherwise EOF.
 *         (This differs from @c fprintf, which returns 'the number of
 * characters transmitted, or a negative value'.)
 * @pre @p sb points to an initialised string buffer.
 * @pre  @p format and any pointers to strings read through format arguments
 *       are not derived from the result of calling @ref strb_cptr or
 *       @ref strb_ptr on the same @p sb; see @ref design_aliasing.
 * @post If successful, the position indicator has advanced by the number of
 * characters generated and the string length was updated as described by
 * @ref strb_write.
 * @post If successful and at least one character was written, the last
 * character written can be removed by @ref strb_unputc. If no characters were
 * written, any previously available @ref strb_unputc is preserved.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_putf(strb_t *restrict sb, const char *restrict format, ...);
#endif

/**
 * @brief Prepare to write characters directly into a string buffer.
 *
 * Allows direct insertion of strings into the buffer, particularly by
 * third-party functions which cannot be modified to operate on a string buffer
 * object. Because it returns an unqualified pointer, this function also
 * provides a mechanism for avoiding casts when calling functions that do not
 * accept the address of a @c const @c char.
 *
 * The @p n parameter indicates the number of characters expected to be written
 * into the buffer (not including any null terminator). If the mode is @ref
 * strb_insert, then @ref strb_write will move characters at the current
 * position upward to make space; otherwise, no characters are moved. Additional
 * storage is allocated if necessary to allow @p n + 1 characters to be written.
 *
 * If fewer than @p n characters are produced, @ref strb_delto can correct the
 * position and, in insertion mode, remove unused space. See
 * @ref design_short_write for an example and the limits in overwrite mode.
 *
 * A successful call always returns character-array storage, never the initial
 * empty-string fallback used by @ref strb_ptr. A zero count therefore allocates
 * storage if none exists; in a freestanding build it fails unless storage was
 * supplied by the caller.
 *
 * A zero count still prepares the buffer. If the position is beyond the old
 * end, the intervening gap is filled with null characters and the length grows
 * to the position. Any previous @ref strb_restore boundary is replaced by the
 * character at the new boundary, even when @p n is zero.
 *
 * @ref strb_split is equivalent to calling this function with a count of zero
 * and, if successful, storing a null character at the returned address.
 * @ref strb_restore can
 * restore the character overwritten by that null.
 *
 * If @ref STRB_HAS_UNPUTC is enabled, a zero count preserves the character previously
 * available to @ref strb_unputc; a nonzero count makes the last prepared character
 * available to it. This is independent of boundary repair by @ref strb_restore.
 *
 * @param[in,out] sb  String buffer.
 * @param         n   The number of characters expected to be written into the
 * buffer.
 * @return A pointer to the position where the first character should be
 * written, or a null pointer on failure, including an unsupported position
 * established by @ref strb_seek.
 * @pre @p sb points to an initialised string buffer.
 * @post If successful, existing characters are preserved, moving upward in
 * insertion mode. A gap between the old end and the old position is filled with
 * null characters. The new end has a null terminator; the caller fills the
 * prepared space.
 * @post If successful, the position indicator has advanced by @p n characters.
 * In insertion mode, the new length is @p n plus the greater of the old length
 * and old position. In overwrite mode, it is the greater of the old length
 * and old position plus @p n.
 * The caller may temporarily overwrite the character at offset @p n, including
 * the final null terminator. Before using the result as a string or performing
 * further editing, restore that boundary character with @ref strb_restore, or
 * preserve or repair it explicitly when @ref STRB_HAS_RESTORE is disabled.
 * Emptying or replacing the whole string also discards the unfinished output.
 *
 * @post After copying up to @p n + 1 characters (including any null terminator)
 * into the buffer at the returned address, the user may call @ref strb_restore
 * to restore the character that was at offset @p n from the current position
 * before the call to @ref strb_write.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
_Optional char *strb_write(strb_t *sb, size_t n);

/**
 * @brief Split a string at the current position.
 *
 * Writes a null character into the buffer at the current position but does not
 * increment the position indicator.
 *
 * This function exists to make it efficient and simple to split or truncate the
 * string in a buffer (as @c strtok does) without moving characters. It is
 * equivalent to calling @ref strb_write with 0 and storing a null character at
 * the returned address if preparation succeeds. If preparation fails, the
 * contents, length and position are unchanged and the error indicator is set.
 *
 * Splitting beyond the current length extends the buffer to the position,
 * zero-filling the gap. This can fail if the position is unsupported, the
 * available fixed storage is insufficient, or storage allocation fails.
 *
 * @param[in,out] sb  String buffer.
 * @return Zero if successful, otherwise @c EOF.
 * @pre @p sb points to an initialised string buffer.
 * @post If successful, the character at the current position is null.
 * @post The position indicator is unmodified. If successful, the string length
 *       is the greater of its previous value and the current position, as for @ref strb_write
 *       with a count of zero.
 * @post If successful, the user may call @ref strb_restore to restore the
 *       character that was at the current position before the call to @ref strb_split.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_split(strb_t *sb);

/**
 * @brief Restore a character that may have been overwritten by a preceding
 * write.
 *
 * Restores the character previously at the current position before the most
 * recent call to @ref strb_write or @ref strb_split.
 *
 * This function exists primarily to make it efficient and simple to write
 * strings (as opposed to unterminated character sequences) directly into a
 * string buffer. Since strings are terminated by a null character, any
 * character overwritten by this terminator must be restored to prevent
 * unintentional truncation.
 *
 * It can also restore the character overwritten by @ref strb_split, which
 * prepares space as if by calling @ref strb_write with a count of zero before
 * writing a null at the current position. Restoration changes only the saved
 * character, not the position or recorded length, and does not undo the output
 * written into space prepared by @ref strb_write.
 *
 * For example, prepending "fish" to "cat" should not result in the string
 * "fish\0at". A call to @ref strb_restore would restore the overwritten
 * character 'c' in-place, regardless of the current editing mode.
 *
 * This is likely to be more efficient than reserving space for one extra
 * character when calling @ref strb_write (to produce "fish\0cat") and then
 * deleting the excess null character by calling @ref strb_unputc (which might
 * need to move characters).
 *
 * @param[in,out] sb  String buffer.
 * @pre @p sb points to an initialised string buffer.
 * @post If there was no intervening call that put, deleted, or restored
 * characters, or that set the position, then the character at the current
 * position is restored the value that it had prior to the most recent call to
 * @ref strb_write or
 *       @ref strb_split.
 */
void strb_restore(strb_t *sb);

/**
 * @deprecated Original name of strb_restore.
 */
#define strb_wrote(sb) strb_restore(sb)

/**
 * @brief Delete characters to a specified position in a string buffer.
 *
 * Deletes characters between the current position and a position specified by
 * the caller. If the mode is @ref strb_insert, then the character at the higher
 * of the two positions is moved to the lower position, and any following
 * characters are moved the same distance; otherwise, no characters are moved.
 * Afterwards, the value of the position indicator is the lower of the two
 * positions. This function may substitute a smaller buffer at the implementer's
 * discretion.
 *
 * See @ref design_short_write for its use in correcting a short direct write.
 *
 * Passing a position greater than the string length is allowed: @c SIZE_MAX or
 * @c (size_t)-1 can be used as a shorthand to delete all characters between the
 * current position and the end of the string.
 * An unsupported current position is treated as @c SIZE_MAX. The new position
 * is supported if the lower endpoint is supported; otherwise it remains
 * unsupported. This operation does not set or clear the error indicator.
 *
 * @param[in,out] sb  String buffer.
 * @param         pos New position, in characters.
 * @pre @p sb points to an initialised string buffer.
 * @post The position indicator is at the lower of @p pos and the previous
 * position and the string length has decreased by not more than the difference
 * between the two.
 * @post A call to @ref strb_restore will have no effect until @ref strb_write
 * has been called.
 */
void strb_delto(strb_t *sb, size_t pos);

/**
 * @brief Empty a string buffer, retaining its storage.
 *
 * Sets the string length and editing position to zero and writes a terminating
 * null character. No storage is allocated or released, and the capacity,
 * editing mode and error indicator are unchanged. This function cannot fail.
 *
 * @param[in,out] sb  String buffer.
 * @pre @p sb points to an initialised string buffer.
 * @post @ref strb_len and @ref strb_tell return zero.
 * @post @ref strb_cptr returns a pointer to an empty string.
 * @post A call to @ref strb_restore has no effect until @ref strb_write is called.
 * @post A call to @ref strb_unputc fails until a character is output.
 */
void strb_empty(strb_t *sb);

/**
 * @brief Copy a string into a string buffer.
 *
 * Replaces the string in a buffer by copying a string.
 *
 * @param[in,out] sb  String buffer.
 * @param[in]     str  A string to be copied as the new content of the buffer.
 * @return Zero if successful, otherwise EOF.
 * @pre @p sb points to an initialised string buffer.
 * @pre  @p str is not derived from the result of calling @ref strb_cptr or
 *       @ref strb_ptr on the same @p sb; see @ref design_aliasing.
 * @post If successful, @ref strb_tell and @ref strb_len return the number of
 * characters copied.
 * @post If successful, the last character copied (if any) can be removed by
 * @ref strb_unputc.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, the contents, editing mode and position are unchanged.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_cpy(strb_t *restrict sb, const char *restrict str);

/**
 * @brief Copy a sequence of characters into a string buffer.
 *
 * Replaces the string in a buffer by copying up to @p n characters from the
 * array designated by @p str, then appends a null terminator. A null character
 * and any characters following it are not copied.
 *
 * @param[in,out] sb   String buffer.
 * @param[in]     str  An array of characters to be copied as the new content of
 * the buffer.
 * @param         n    Maximum number of characters to copy from @p str.
 * @return Zero if successful, otherwise EOF.
 * @pre @p sb points to an initialised string buffer.
 * @pre  @p str is not derived from the result of calling @ref strb_cptr or
 *       @ref strb_ptr on the same @p sb; see @ref design_aliasing.
 * @post If successful, @ref strb_tell and @ref strb_len return the number of
 * characters copied.
 * @post If successful, the last character copied (if any) can be removed by
 * @ref strb_unputc.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, the contents, editing mode and position are unchanged.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_ncpy(strb_t *restrict sb, const char *restrict str, size_t n);

#if !STRB_FREESTANDING

/**
 * @brief Print a generated string into a string buffer.
 *
 * Replaces the string in a buffer by generating characters under control of
 * @p format.
 *
 * @param[in,out] sb       String buffer.
 * @param[in]     format   Specifies how to convert subsequent arguments to
 * generate a string.
 * @param         args     Variable argument list to be substituted into the
 * generated string.
 * @return Zero if successful, otherwise EOF.
 *         (This differs from @c vsprintf, which returns 'the number of
 * characters written in the array, not counting the terminating null character,
 * or a negative value'.)
 * @pre @p sb points to an initialised string buffer.
 * @pre  @p format and any pointers to strings read through format arguments
 *       are not derived from the result of calling @ref strb_cptr or
 *       @ref strb_ptr on the same @p sb; see @ref design_aliasing.
 * @post If successful, @ref strb_tell and @ref strb_len return the number of
 * characters generated.
 * @post If successful, the last character written can be removed by @ref
 * strb_unputc.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, the contents, editing mode and position are unchanged.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_vprintf(strb_t *restrict sb, const char *restrict format,
                 va_list args);

/**
 * @brief Print a generated string into a string buffer.
 *
 * Replaces the string in a buffer by generating characters under control of
 * @p format.
 *
 * @param[in,out] sb       String buffer.
 * @param[in]     format   Specifies how to convert subsequent arguments to
 * generate a string.
 * @param         ...      Arguments to be substituted into the generated
 * string.
 * @return Zero if successful, otherwise EOF.
 *         (This differs from @c sprintf, which returns 'the number of
 * characters written in the array, not counting the terminating null character,
 * or a negative value'.)
 * @pre @p sb points to an initialised string buffer.
 * @pre  @p format and any pointers to strings read through format arguments
 *       are not derived from the result of calling @ref strb_cptr or
 *       @ref strb_ptr on the same @p sb; see @ref design_aliasing.
 * @post If successful, @ref strb_tell and @ref strb_len return the number of
 * characters generated.
 * @post If successful, the last character written can be removed by @ref
 * strb_unputc.
 * @post If successful, a call to @ref strb_restore will have no effect until
 *       @ref strb_write has been called.
 * @post On failure, the contents, editing mode and position are unchanged.
 * @post On failure, a call to @ref strb_error will return true until
 *       @ref strb_clearerr has been called.
 */
int strb_printf(strb_t *restrict sb, const char *restrict format, ...);
#endif

/**
 * @brief Get the error indicator of a string buffer.
 *
 * Additional storage for the underlying character array may be allocated
 * automatically as the string grows, for example because of calls to @ref
 * strb_puts. When using a character array passed to @ref strb_use or @ref
 * strb_reuse, or an internal buffer of fixed size, any attempt to allocate more
 * storage fails. If any attempt at storage allocation fails, the state of the
 * buffer, mode, and position indicator are as if the failed operation had never
 * been attempted. This allows use in interactive software running on machines
 * with limited physical memory and no swap file.
 *
 * An error indicator is stored to allow deferred error handling. Its value can
 * be read at any time by calling @ref strb_error. An error can only be cleared
 * explicitly (by calling @ref strb_clearerr). The error indicator is set as a
 * side-effect of any function that returns an error value, including because of
 * attempts to output at an unsupported position or select an unsupported
 * editing mode. It is also set by @ref strb_reuse if
 * the initial contents cannot be reused. Consequently, it is a reliable
 * indication of whether the current string is valid.
 *
 * @param[in] sb  String buffer.
 * @return True if an error occurred since the most recent call to @ref
 * strb_clearerr, otherwise false.
 * @pre @p sb points to an initialised string buffer.
 */
#ifdef STRB__DEFINE_ERROR
STRB__INLINE bool strb_error(strb_t const *sb)
{
    return (sb->p.flags & STRB__F_ERR) != 0;
}
#else
bool strb_error(strb_t const *sb);
#endif

/**
 * @brief Clear the error indicator of a string buffer.
 *
 * @param[in,out] sb  String buffer.
 * @pre @p sb points to an initialised string buffer.
 * @post A call to @ref strb_error will return false until an error occurs.
 */
#ifdef STRB__DEFINE_ERROR
STRB__INLINE void strb_clearerr(strb_t *sb)
{
    sb->p.flags &= ~STRB__F_ERR;
}
#else
void strb_clearerr(strb_t *sb);
#endif

#undef STRB__INLINE
#undef STRB__DEFINE_CORE
#undef STRB__DEFINE_MODE
#undef STRB__DEFINE_ERROR
#undef STRB__DEFINE_POS

#endif // STRB_H
