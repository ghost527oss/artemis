You are redesigning the frontend of an EXISTING Forest & Animal Welfare application.

IMPORTANT:
This is a frontend redesign and feature expansion, NOT a request to rebuild the existing application from scratch.

The existing application already contains functionality such as:
• Forest health overview
• Map
• Reports
• Community feed
• Rescue network
• Rescue teams
• Rescue centers
• Report system
• Existing data and application logic

DO NOT destroy, rewrite, or unnecessarily modify existing functionality.

Your first responsibility is to protect the existing application.

==================================================
1. BEFORE MODIFYING ANYTHING
==================================================

First inspect the entire existing project.

Understand:
• current file structure
• HTML
• CSS
• JavaScript
• data structures
• localStorage usage
• existing navigation
• existing event listeners
• existing APIs
• existing application state
• existing components/features

Do not immediately start coding.

Create a short analysis describing:
1. Existing architecture
2. Existing frontend components
3. Existing functionality that must be preserved
4. Files that should NOT be unnecessarily modified
5. Files that should be created for the new frontend
6. How the new design can be integrated safely

==================================================
2. PROTECTION RULE

The existing application must continue working.

DO NOT:
• delete existing features
• replace working JavaScript unnecessarily
• change existing data structures without a reason
• remove existing API functionality
• remove existing localStorage functionality
• replace the entire application with a new implementation
• overwrite working functionality merely to simplify the code

If an existing file is very large, DO NOT rewrite the entire file just to change its appearance.

Separate visual changes from application logic whenever possible.

==================================================
3. CREATE A SEPARATE FRONTEND DESIGN SYSTEM

Create separate files for the new visual system.

Prefer a structure such as:

frontend/
themes/
forest-theme.css
glass-theme.css
neumorphic-theme.css

components/
bottom-toolbar.css
progress-screen.css
plant-view.css
plant-action-menu.css
database-screen.css
tools-screen.css
settings-screen.css
information-modal.css

design/
variables.css
animations.css

js/
plant-system.js
navigation.js
image-growth.js

Adapt this structure to the existing project rather than blindly creating duplicate architecture.

The purpose is to make the new design modular.

A future AI agent should be able to modify:
• colors
• glass effects
• shadows
• animations
• toolbar
• plant visualization
• screens

without touching the application's core logic.

==================================================
4. DESIGN LANGUAGE

The new interface should combine:

• Forest-inspired visual identity
• Neumorphism
• Glassmorphism
• Soft depth
• Organic shapes
• Modern mobile-first design
• Full-screen application experience
• Smooth transitions
• Subtle animations

The application should feel like a modern environmental/wildlife application rather than a webpage.

DO NOT use emojis anywhere in the application UI.

This is an explicit requirement.

Do not replace emojis with other decorative Unicode symbols.

Use:
• SVG icons
• CSS shapes
• icon components
• proper graphical assets

where icons are required.

==================================================
5. MOBILE-FIRST FULL-SCREEN DESIGN

The application must occupy the full available screen.

Do not make it look like a normal webpage with:
• default browser margins
• giant default headings
• unstyled buttons
• browser-default checkboxes
• plain HTML navigation

The current screenshot shows this problem.

Create a proper application shell.

The main viewport should behave like a mobile application.

Account for:
• mobile screen dimensions
• safe areas
• bottom navigation
• scrolling
• touch targets
• browser address-bar limitations
• responsive layouts

Use:

min-height: 100dvh;

where appropriate instead of relying only on 100vh.

==================================================
6. INITIAL / PROGRESS EXPERIENCE

The primary screen should be the user's plant-growth/progress experience.

The visual environment should be predominantly green.

The background should contain a subtle leafy/forest texture.

Do not make the texture visually noisy.

The screen should have depth using:
• gradients
• transparency
• blur
• shadows
• subtle highlights

The design should use a glassmorphic/neumorphic visual hierarchy.

==================================================
7. TOP AREA

The top portion of the screen should contain:

LEFT:
A tree/forest visual element or application identity.

RIGHT:
A sun control/visual.

The sun should be visually integrated into the environment rather than appearing as a generic button.

Use an actual graphical/SVG/CSS visual instead of an emoji.

The sun can later be connected to:
• theme
• time of day
• progress
• environmental state

but do not invent functionality that has not been requested.

==================================================
8. CENTRAL 3D PLANT

The primary visual object should be the user's plant.

It should visually appear as a 3D/3D-inspired plant growing from soil.

At the bottom of the plant area:
• visible soil
• depth
• organic shape
• subtle texture

The plant should be the central focus of the Progress screen.

Do not simply display a static plant image.

Create the plant as a scalable visual system.

Possible implementation options:
• CSS/SVG layered plant
• procedural SVG
• lightweight 3D rendering if genuinely justified

Prefer the simplest technology that provides the required visual effect.

Do NOT introduce a large 3D library just for decoration unless necessary.

==================================================
9. PLANT GROWTH SYSTEM

The user should be able to plant a virtual tree/plant.

Initial state:

SEED
↓
SPROUT
↓
SMALL PLANT
↓
GROWING PLANT
↓
LARGER PLANT
↓
MATURE TREE

The growth should be visually progressive.

Do not simply switch between unrelated images.

The system should support stages.

Create a data structure such as:

plant:
species
stage
growthProgress
plantedAt
uploads
growthHistory

Do not hard-code the architecture in a way that prevents future plant species.

==================================================
10. PHOTO-BASED GROWTH

The user will upload pictures of their real plant over time.

These photographs should contribute to the virtual plant's growth/progress.

The exact growth algorithm should be modular.

Create something similar to:

calculateGrowth(uploadHistory)

The first version can use a simple deterministic progression.

DO NOT pretend that image recognition or AI plant analysis exists if it has not actually been implemented.

Keep the growth calculation separate from the UI.

This will allow a future AI/image-analysis system to replace the simple calculation.

Example conceptual structure:

Photo uploads
↓
Upload history
↓
Growth calculation
↓
Plant growth state
↓
3D visual stage

==================================================
11. PROGRESS SCREEN ACTION BUTTON

There should be a circular floating action button near the bottom-right.

IMPORTANT:
This button appears ONLY on the Progress screen.

It should not appear on:
• Database
• Tools
• Settings

Clicking it should reveal exactly two actions:

1. Plant a Tree
2. Upload a Picture

Use a smooth expansion animation.

Do not use emojis.

Use proper icons.

The interaction should feel like an integrated part of the interface rather than a browser button.

==================================================
12. PLANT A TREE

When the user selects:

Plant a Tree

create the user's plant.

The initial visual should be a seed.

Then allow the plant to progress through growth stages.

The plant state must persist.

If the existing application uses localStorage, integrate with that system rather than creating an incompatible second storage system.

Do not lose the plant when the page is refreshed.

If a backend/database already exists, design the system so the local implementation can later be connected to it.

==================================================
13. UPLOAD A PICTURE

When the user selects:

Upload a Picture

allow the user to select/upload a plant photograph.

Store the upload metadata appropriately.

If image storage is currently local-only, make that limitation explicit.

Do not pretend that the image has been uploaded to a remote database unless an actual backend exists.

After successful upload:
• update growth progress
• update the plant visual
• record the event
• update relevant UI

==================================================
14. PLANT INFORMATION BUTTON

Near the plant/action area, include a small question-mark information control.

This should provide information about the user's current plant stage.

When clicked, show ONE useful tip at a time.

Examples:

Seed:
"Keep the soil consistently moist."

Sprout:
"Provide sufficient light while avoiding harsh conditions."

Growing:
"Monitor new growth and keep the plant healthy."

IMPORTANT:
These are only examples.

The actual tips should come from a structured data source.

Create a data structure such as:

plantTips = {
seed: [...],
sprout: [...],
growing: [...],
mature: [...]
}

The system should be able to retrieve tips based on the current plant stage.

Do not hard-code the tip directly into the visual component.

==================================================
15. DATABASE SCREEN

The second bottom-toolbar destination should be the Database.

This screen should initially provide access to plant/environmental knowledge.

Design it so that it can later contain:

• plant names
• plant photographs
• plant information
• habitat
• environmental benefits
• uses
• care information
• species information
• search
• categories
• filters

The database should NOT be visually designed as a giant raw table.

Use modern cards/search interfaces.

Each plant could eventually have:

Plant
├── Name
├── Images
├── Description
├── Habitat
├── Benefits
├── Care
├── Environmental role
└── Additional information

Build the frontend so additional plant records can be added later without redesigning the screen.

==================================================
16. BOTTOM TOOLBAR

Create a floating oval-shaped bottom navigation toolbar.

It should feel like a glass/neumorphic control floating above the application.

Four destinations:

1. Progress
2. Database
3. Tools
4. Settings

The toolbar should:
• have rounded/oval geometry
• use glassmorphism
• have subtle shadow/depth
• indicate the active screen
• have proper icons
• work smoothly on mobile
• remain accessible above the bottom safe area

Do not use emojis.

Use SVG/icon assets.

The toolbar should not obscure application content.

==================================================
17. PROGRESS NAVIGATION

Progress is the default screen.

When Progress is active:

SHOW:
• forest/leafy background
• sun
• plant
• soil
• growth information
• question-mark information control
• floating plant action button
• bottom navigation

When another toolbar destination is active:

HIDE:
• Progress-specific floating plant action button

The plant-growth interface should remain isolated from unrelated screens.

==================================================
18. DATABASE ARCHITECTURE

Do not build the plant database as static HTML if it can reasonably be represented as structured data.

Use a structure that can later be replaced by:
• local JSON
• API
• FastAPI backend
• database

For example:

plants = [
{
id: "...",
name: "...",
scientificName: "...",
images: [],
description: "...",

plants = [
{
id: "...",
name: "...",
scientificName: "...",
images: [],
description: "...",
habitat: "...",
benefits: [],
care: {}
}
]

The frontend should consume this data rather than duplicating plant information throughout the UI.

==================================================
19. EXISTING APPLICATION INTEGRATION

The redesign must NOT remove the existing Forest & Animal Welfare functionality.

The existing features such as:
• reports
• maps
• rescue
• community feed
• forest monitoring

must remain accessible.

The new four-section navigation should become the new primary application shell.

Existing features can be placed under appropriate sections, especially Tools, Database, or other appropriate destinations.

Do not delete existing functionality simply because it is not visible on the new Progress screen.

==================================================
20. RESPONSIVE DESIGN

Design for:

• mobile
• tablet
• desktop

Mobile is the primary target.

Do not allow desktop layouts to destroy the mobile experience.

Use responsive CSS rather than hard-coded screen dimensions.

==================================================
21. PERFORMANCE

Keep the interface lightweight.

Avoid:
• unnecessary libraries
• huge image files
• expensive continuous animations
• unnecessary JavaScript
• unnecessary 3D engines

Animations should be subtle and performant.

Do not run expensive rendering loops when the user cannot see them.

==================================================
22. ACCESSIBILITY

Use:
• meaningful labels
• accessible buttons
• keyboard navigation where appropriate
• sufficient contrast
• appropriate touch-target sizes
• reduced-motion support

Do not rely on color alone to communicate state.

==================================================
23. TESTING AFTER IMPLEMENTATION

After implementing the redesign, test:

1. Application starts.
2. Existing functionality still works.
3. Progress screen loads.
4. Bottom toolbar works.
5. Progress button works.
6. Database button works.
7. Tools button works.
8. Settings button works.
9. Floating action button appears only on Progress.
10. Plant a Tree works.
11. Plant persists after refresh.
12. Upload Picture works.
13. Upload changes growth state.
14. Plant growth stage changes correctly.
15. Question-mark button displays one appropriate tip.
16. Database can display plant information.
17. Existing reports/maps/rescue functionality remains accessible.
18. No emojis appear in the UI.
19. Mobile layout works correctly.
20. No console errors are produced.

==================================================
24. VISUAL QA

Do not rely only on code inspection.

Actually inspect the rendered application.

Check for:
• overflowing elements
• clipped text
• overlapping controls
• toolbar covering content
• broken animations
• incorrect spacing
• unreadable text
• broken buttons
• poor contrast
• layout problems on small screens

If browser/device testing is available, use it.

Fix visual problems before declaring the redesign complete.

==================================================
25. FILE SAFETY

Before modifying existing files:

Create a clear separation between:
• existing application logic
• new design system
• new plant-growth system
• new navigation system

If a file must be modified substantially, explain why.

Do not silently overwrite major existing functionality.

Prefer creating new CSS/JS/component files and integrating them into the existing application.

==================================================
26. DOCUMENTATION

Create/update:

FRONTEND_DESIGN.md

Document:
• visual design system
• color system
• typography
• glassmorphism rules
• neumorphism rules
• spacing
• components
• navigation
• responsive behavior

PLANT_SYSTEM.md

Document:
• plant states
• growth stages
• photo upload behavior
• growth calculation
• persistence
• future AI/image-analysis integration

DATABASE_DESIGN.md

Document:
• plant data structure
• tips structure
• future searchable plant database
• how the frontend can later connect to a backend

PROJECT_STATE.md

Document:
• completed work
• current work
• next work
• known issues
• files changed
• tests performed

==================================================
27. IMPLEMENTATION ORDER

DO NOT implement everything simultaneously.

Use this order:

PHASE 1
Inspect existing application and document architecture.

PHASE 2
Create the new visual/design system without destroying existing functionality.

PHASE 3
Create the full-screen application shell.

PHASE 4
Create bottom navigation:
Progress
Database
Tools
Settings

PHASE 5
Build the Progress screen visually.

PHASE 6
Build the plant visualization and soil.

PHASE 7
Implement plant stages and persistence.

PHASE 8
Implement Plant a Tree.

PHASE 9
Implement Upload Picture and growth progression.

PHASE 10
Implement plant-stage tips.

PHASE 11
Build the Database screen and structured plant data.

PHASE 12
Integrate existing Forest & Animal Welfare features.

PHASE 13
Test the entire application.

PHASE 14
Perform visual QA.

PHASE 15
Update all documentation.

After EACH phase:
• test
• verify
• document
• confirm that previous functionality still works

==================================================
28. FINAL RULE

DO NOT optimize for writing the most code.

Optimize for:

SAFE CHANGES
+
MODULAR DESIGN
+
VISUAL QUALITY
+
FUNCTIONALITY
+
TESTING
+
DOCUMENTATION

If you are uncertain whether a change could destroy existing functionality, STOP and inspect the existing implementation before changing it.

Never guess about existing code.

Never claim that something works without testing it.

==================================================
29. TECHNOLOGY FREEDOM

You are NOT restricted to Python.

Use the most appropriate technology for each part of the application.

The application may use multiple programming languages, markup languages,
stylesheet technologies, graphics technologies, and libraries when they
provide a genuine technical advantage.

Do NOT force Python to perform frontend tasks that are better handled by
browser-native technologies.

Preferred responsibilities:

PYTHON / FASTAPI:
• Backend APIs
• Business logic
• Database operations
• Data processing
• Authentication
• Server-side functionality

HTML:
• Page/application structure
• Semantic elements
• Component structure

CSS:
• Visual design
• Layout
• Responsive design
• Glassmorphism
• Neumorphism
• Gradients
• Shadows
• Blur
• Transitions
• Animations
• Visual depth
• Mobile interface

JAVASCRIPT:
• Frontend interactions
• Application state
• Navigation
• User interactions
• Plant growth behavior
• Image upload handling
• API communication
• Dynamic rendering

TYPESCRIPT:
May be used instead of JavaScript if the frontend becomes complex enough
that strong typing materially improves maintainability.

SVG:
Use where appropriate for:
• Icons
• Plant illustrations
• Environmental graphics
• Scalable interface graphics
• Lightweight animated graphics

WEBGL / THREE.JS:
May be used when genuine 3D rendering provides a meaningful benefit.

However, DO NOT introduce Three.js, WebGL, or another large graphics
framework merely because the requirement says "3D-looking."

For simple plant growth visualization, prefer:
1. SVG
2. CSS
3. Canvas
4. Lightweight JavaScript

Use a full 3D engine only when the visual requirement genuinely needs
real-time 3D.

==================================================
30. TECHNOLOGY SELECTION RULE

Before introducing a technology, determine:

1. What problem does it solve?
2. Why is the existing technology insufficient?
3. What additional dependency does it introduce?
4. What performance cost does it introduce?
5. Does it make the application harder to maintain?
6. Is there a simpler solution?

Choose the simplest technology that achieves the required result.

Do NOT use a technology merely because it is impressive.

==================================================
31. FRONTEND/BACKEND SEPARATION

Keep frontend presentation separate from backend logic.

The frontend should not contain unnecessary backend logic.

The backend should not attempt to generate complex frontend styling.

Use APIs to communicate between them.

Conceptually:

USER
↓
FRONTEND
HTML + CSS + JavaScript/SVG
↓
API
↓
FASTAPI
↓
BUSINESS LOGIC
↓
DATABASE

The frontend should remain independently developable.

The backend should remain independently testable.

==================================================
32. VISUAL IMPLEMENTATION PRIORITY

For visual requirements, prioritize browser-native technologies.

For example:

"Glassmorphism"
→ CSS backdrop-filter, transparency, borders, shadows, gradients

"Neumorphism"
→ CSS shadows, highlights, rounded surfaces

"Animated plant"
→ SVG/CSS/JavaScript

"3D-looking plant"
→ layered SVG/CSS or lightweight graphics

"Actual interactive 3D plant"
→ WebGL/Three.js if justified

Do not attempt to implement these visual effects using Python when
browser technologies are more appropriate.

==================================================
33. DEPENDENCY DISCIPLINE

Using another language or library is permitted, but every additional
dependency must have a purpose.

Before adding a dependency, explain:

DEPENDENCY:
[Name]

PURPOSE:
[What it provides]

WHY NEEDED:
[Why CSS/HTML/JavaScript/current tools are insufficient]

COST:
[Bundle size, complexity, performance, maintenance]

ALTERNATIVE:
[Simple alternative considered]

Then choose the appropriate solution.

==================================================
34. DO NOT CONSTRAIN THE DESIGN

If the current implementation prevents the requested visual design,
you are allowed to introduce the appropriate frontend technology.

Do not preserve an inefficient implementation merely because the
original application was written differently.

However, preserve existing APPLICATION FUNCTIONALITY and DATA.

Change the implementation when necessary, but do not destroy behavior.

==================================================
35. VISUAL-FIRST ENGINEERING

For frontend design tasks:

1. Identify the visual requirement.
2. Select the appropriate technology.
3. Implement the visual component independently.
4. Test it.
5. Integrate it with existing application state.
6. Verify that existing functionality still works.

The goal is not to make everything use the same programming language.

The goal is to make each layer use the technology that is technically
appropriate for its responsibility.