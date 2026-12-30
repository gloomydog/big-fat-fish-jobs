#pragma once
// Windows の opengl32.dll は OpenGL 1.1 までの関数しか持たないので、残りは起動時に取り寄せる (gfx_gl.c の gl_load)
#define GLFN(X) X(ActiveTexture,ACTIVETEXTURE) X(AttachShader,ATTACHSHADER) X(BindBuffer,BINDBUFFER) X(BindBufferBase,BINDBUFFERBASE) X(BindFramebuffer,BINDFRAMEBUFFER) X(BindRenderbuffer,BINDRENDERBUFFER) X(BindVertexArray,BINDVERTEXARRAY) X(BlitFramebuffer,BLITFRAMEBUFFER) X(BufferData,BUFFERDATA) X(BufferSubData,BUFFERSUBDATA) X(CheckFramebufferStatus,CHECKFRAMEBUFFERSTATUS) X(CompileShader,COMPILESHADER) X(CompressedTexImage2D,COMPRESSEDTEXIMAGE2D) X(CreateProgram,CREATEPROGRAM) X(CreateShader,CREATESHADER) X(DeleteFramebuffers,DELETEFRAMEBUFFERS) X(DeleteProgram,DELETEPROGRAM) X(DeleteRenderbuffers,DELETERENDERBUFFERS) X(DeleteShader,DELETESHADER) X(EnableVertexAttribArray,ENABLEVERTEXATTRIBARRAY) X(FramebufferRenderbuffer,FRAMEBUFFERRENDERBUFFER) X(FramebufferTexture2D,FRAMEBUFFERTEXTURE2D) X(GenBuffers,GENBUFFERS) X(GenerateMipmap,GENERATEMIPMAP) X(GenFramebuffers,GENFRAMEBUFFERS) X(GenRenderbuffers,GENRENDERBUFFERS) X(GenVertexArrays,GENVERTEXARRAYS) X(GetProgramInfoLog,GETPROGRAMINFOLOG) X(GetProgramiv,GETPROGRAMIV) X(GetShaderInfoLog,GETSHADERINFOLOG) X(GetShaderiv,GETSHADERIV) X(GetUniformBlockIndex,GETUNIFORMBLOCKINDEX) X(GetUniformLocation,GETUNIFORMLOCATION) X(LinkProgram,LINKPROGRAM) X(RenderbufferStorageMultisample,RENDERBUFFERSTORAGEMULTISAMPLE) X(ShaderSource,SHADERSOURCE) X(Uniform1f,UNIFORM1F) X(Uniform1i,UNIFORM1I) X(Uniform2f,UNIFORM2F) X(Uniform3f,UNIFORM3F) X(Uniform3fv,UNIFORM3FV) X(Uniform4f,UNIFORM4F) X(Uniform4fv,UNIFORM4FV) X(UniformBlockBinding,UNIFORMBLOCKBINDING) X(UniformMatrix4fv,UNIFORMMATRIX4FV) X(UseProgram,USEPROGRAM) X(VertexAttribIPointer,VERTEXATTRIBIPOINTER) X(VertexAttribPointer,VERTEXATTRIBPOINTER)
#define X(n,t) extern PFNGL##t##PROC p_gl##n;
GLFN(X)
#undef X
#define glActiveTexture p_glActiveTexture
#define glAttachShader p_glAttachShader
#define glBindBuffer p_glBindBuffer
#define glBindBufferBase p_glBindBufferBase
#define glBindFramebuffer p_glBindFramebuffer
#define glBindRenderbuffer p_glBindRenderbuffer
#define glBindVertexArray p_glBindVertexArray
#define glBlitFramebuffer p_glBlitFramebuffer
#define glBufferData p_glBufferData
#define glBufferSubData p_glBufferSubData
#define glCheckFramebufferStatus p_glCheckFramebufferStatus
#define glCompileShader p_glCompileShader
#define glCompressedTexImage2D p_glCompressedTexImage2D
#define glCreateProgram p_glCreateProgram
#define glCreateShader p_glCreateShader
#define glDeleteFramebuffers p_glDeleteFramebuffers
#define glDeleteProgram p_glDeleteProgram
#define glDeleteRenderbuffers p_glDeleteRenderbuffers
#define glDeleteShader p_glDeleteShader
#define glEnableVertexAttribArray p_glEnableVertexAttribArray
#define glFramebufferRenderbuffer p_glFramebufferRenderbuffer
#define glFramebufferTexture2D p_glFramebufferTexture2D
#define glGenBuffers p_glGenBuffers
#define glGenerateMipmap p_glGenerateMipmap
#define glGenFramebuffers p_glGenFramebuffers
#define glGenRenderbuffers p_glGenRenderbuffers
#define glGenVertexArrays p_glGenVertexArrays
#define glGetProgramInfoLog p_glGetProgramInfoLog
#define glGetProgramiv p_glGetProgramiv
#define glGetShaderInfoLog p_glGetShaderInfoLog
#define glGetShaderiv p_glGetShaderiv
#define glGetUniformBlockIndex p_glGetUniformBlockIndex
#define glGetUniformLocation p_glGetUniformLocation
#define glLinkProgram p_glLinkProgram
#define glRenderbufferStorageMultisample p_glRenderbufferStorageMultisample
#define glShaderSource p_glShaderSource
#define glUniform1f p_glUniform1f
#define glUniform1i p_glUniform1i
#define glUniform2f p_glUniform2f
#define glUniform3f p_glUniform3f
#define glUniform3fv p_glUniform3fv
#define glUniform4f p_glUniform4f
#define glUniform4fv p_glUniform4fv
#define glUniformBlockBinding p_glUniformBlockBinding
#define glUniformMatrix4fv p_glUniformMatrix4fv
#define glUseProgram p_glUseProgram
#define glVertexAttribIPointer p_glVertexAttribIPointer
#define glVertexAttribPointer p_glVertexAttribPointer
