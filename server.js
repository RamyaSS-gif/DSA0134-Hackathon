const express = require('express');
const fs = require('fs');
const path = require('path');

const app = express();
const PORT = process.env.PORT || 3000;
const DATA_FILE = path.join(__dirname, 'data.json');

app.use(express.json());
app.use(express.static(path.join(__dirname, 'public')));

const store = {
  courses: [],
  students: []
};

const letterGradeFromPoints = (points) => {
  if (points >= 3.7) return 'A';
  if (points >= 3.3) return 'A-';
  if (points >= 3.0) return 'B+';
  if (points >= 2.7) return 'B';
  if (points >= 2.3) return 'B-';
  if (points >= 2.0) return 'C+';
  if (points >= 1.7) return 'C';
  if (points >= 1.3) return 'C-';
  if (points >= 1.0) return 'D';
  return 'F';
};

const calculateCGPA = (student) => {
  if (!student.courses || student.courses.length === 0) return 0.0;
  let totalPoints = 0;
  let totalCredits = 0;
  student.courses.forEach((course) => {
    totalPoints += course.gradePoints * course.credits;
    totalCredits += course.credits;
  });
  if (totalCredits === 0) return 0.0;
  return parseFloat((totalPoints / totalCredits).toFixed(2));
};

const normalizeCourse = (course) => ({
  code: course.code.trim(),
  name: course.name.trim(),
  credits: Number(course.credits),
  gradePoints: Number(course.gradePoints || 0),
  letterGrade: letterGradeFromPoints(Number(course.gradePoints || 0))
});

const saveData = () => {
  fs.writeFileSync(DATA_FILE, JSON.stringify(store, null, 2), 'utf8');
};

const loadData = () => {
  try {
    const content = fs.readFileSync(DATA_FILE, 'utf8');
    const data = JSON.parse(content);
    if (data && data.courses && data.students) {
      store.courses = data.courses;
      store.students = data.students;
    }
  } catch (error) {
    if (error.code !== 'ENOENT') {
      console.error('Unable to load data:', error.message);
    }
  }
};

const initDemoData = () => {
  if (store.courses.length || store.students.length) return;

  store.courses = [
    { code: 'CS101', name: 'Intro to Programming', credits: 3, gradePoints: 0, letterGrade: 'F' },
    { code: 'CS201', name: 'Data Structures', credits: 3, gradePoints: 0, letterGrade: 'F' },
    { code: 'MA101', name: 'Calculus I', credits: 4, gradePoints: 0, letterGrade: 'F' },
    { code: 'CS301', name: 'Algorithms', credits: 3, gradePoints: 0, letterGrade: 'F' },
    { code: 'CS501', name: 'Machine Learning', credits: 3, gradePoints: 0, letterGrade: 'F' },
    { code: 'CS601', name: 'Deep Learning Research', credits: 3, gradePoints: 0, letterGrade: 'F' }
  ];

  store.students = [
    {
      id: 1001,
      name: 'Alice Johnson',
      age: 20,
      email: 'alice@uni.edu',
      department: 'Computer Science',
      year: 2,
      type: 'Undergraduate',
      major: 'Software Engineering',
      scholarship: true,
      courses: [
        { code: 'CS101', name: 'Intro to Programming', credits: 3, gradePoints: 3.7, letterGrade: letterGradeFromPoints(3.7) },
        { code: 'CS201', name: 'Data Structures', credits: 3, gradePoints: 3.3, letterGrade: letterGradeFromPoints(3.3) },
        { code: 'MA101', name: 'Calculus I', credits: 4, gradePoints: 3.0, letterGrade: letterGradeFromPoints(3.0) }
      ]
    },
    {
      id: 1002,
      name: 'Bob Smith',
      age: 21,
      email: 'bob@uni.edu',
      department: 'Electrical Engineering',
      year: 3,
      type: 'Undergraduate',
      major: 'Embedded Systems',
      scholarship: false,
      courses: [
        { code: 'CS101', name: 'Intro to Programming', credits: 3, gradePoints: 2.7, letterGrade: letterGradeFromPoints(2.7) },
        { code: 'MA101', name: 'Calculus I', credits: 4, gradePoints: 2.3, letterGrade: letterGradeFromPoints(2.3) }
      ]
    },
    {
      id: 2001,
      name: 'Carol Davis',
      age: 25,
      email: 'carol@uni.edu',
      department: 'Computer Science',
      year: 1,
      type: 'Postgraduate',
      researchTopic: 'Neural Networks for NLP',
      supervisor: 'Dr. Alan Turing',
      funded: true,
      courses: [
        { code: 'CS501', name: 'Machine Learning', credits: 3, gradePoints: 4.0, letterGrade: letterGradeFromPoints(4.0) },
        { code: 'CS601', name: 'Deep Learning Research', credits: 3, gradePoints: 3.7, letterGrade: letterGradeFromPoints(3.7) }
      ]
    },
    {
      id: 2002,
      name: 'David Lee',
      age: 27,
      email: 'david@uni.edu',
      department: 'Mathematics',
      year: 2,
      type: 'Postgraduate',
      researchTopic: 'Topology and Graph Theory',
      supervisor: 'Dr. Emmy Noether',
      funded: false,
      courses: [
        { code: 'CS301', name: 'Algorithms', credits: 3, gradePoints: 3.3, letterGrade: letterGradeFromPoints(3.3) }
      ]
    }
  ];

  store.students.forEach((student) => {
    student.cgpa = calculateCGPA(student);
  });
};

const findStudent = (id) => store.students.find((student) => student.id === Number(id));
const findCourse = (code) => store.courses.find((course) => course.code.toUpperCase() === code.toUpperCase());

app.get('/api/students', (req, res) => {
  res.json(store.students);
});

app.get('/api/students/:id', (req, res) => {
  const student = findStudent(req.params.id);
  if (!student) return res.status(404).json({ error: 'Student not found.' });
  res.json(student);
});

app.post('/api/students', (req, res) => {
  const payload = req.body;
  const id = Number(payload.id);
  if (!id || id <= 0) return res.status(400).json({ error: 'Student ID must be a positive number.' });
  if (findStudent(id)) return res.status(409).json({ error: 'Student ID already exists.' });
  if (!payload.name || !payload.email || !payload.department) {
    return res.status(400).json({ error: 'Name, email, and department are required.' });
  }
  const student = {
    id,
    name: payload.name.trim(),
    age: Number(payload.age) || 18,
    email: payload.email.trim(),
    department: payload.department.trim(),
    year: Number(payload.year) || 1,
    type: payload.type === 'Postgraduate' ? 'Postgraduate' : 'Undergraduate',
    courses: []
  };

  if (student.type === 'Undergraduate') {
    student.major = payload.major ? payload.major.trim() : 'Undeclared';
    student.scholarship = payload.scholarship === true;
  } else {
    student.researchTopic = payload.researchTopic ? payload.researchTopic.trim() : 'TBD';
    student.supervisor = payload.supervisor ? payload.supervisor.trim() : 'TBD';
    student.funded = payload.funded === true;
  }
  student.cgpa = 0.0;
  store.students.push(student);
  saveData();
  res.status(201).json(student);
});

app.put('/api/students/:id', (req, res) => {
  const student = findStudent(req.params.id);
  if (!student) return res.status(404).json({ error: 'Student not found.' });
  const payload = req.body;
  if (payload.name) student.name = payload.name.trim();
  if (payload.email) student.email = payload.email.trim();
  if (payload.department) student.department = payload.department.trim();
  if (payload.year) student.year = Number(payload.year);
  if (student.type === 'Undergraduate') {
    if (payload.major) student.major = payload.major.trim();
    if (typeof payload.scholarship === 'boolean') student.scholarship = payload.scholarship;
  } else {
    if (payload.researchTopic) student.researchTopic = payload.researchTopic.trim();
    if (payload.supervisor) student.supervisor = payload.supervisor.trim();
    if (typeof payload.funded === 'boolean') student.funded = payload.funded;
  }
  student.cgpa = calculateCGPA(student);
  saveData();
  res.json(student);
});

app.delete('/api/students/:id', (req, res) => {
  const index = store.students.findIndex((student) => student.id === Number(req.params.id));
  if (index === -1) return res.status(404).json({ error: 'Student not found.' });
  const deleted = store.students.splice(index, 1)[0];
  saveData();
  res.json(deleted);
});

app.get('/api/courses', (req, res) => {
  res.json(store.courses);
});

app.post('/api/courses', (req, res) => {
  const payload = req.body;
  if (!payload.code || !payload.name || !payload.credits) {
    return res.status(400).json({ error: 'Course code, name, and credits are required.' });
  }
  const code = payload.code.trim().toUpperCase();
  if (findCourse(code)) return res.status(409).json({ error: 'Course already exists.' });
  const course = normalizeCourse({
    code,
    name: payload.name,
    credits: Number(payload.credits),
    gradePoints: 0
  });
  store.courses.push(course);
  saveData();
  res.status(201).json(course);
});

app.post('/api/students/:id/enroll', (req, res) => {
  const student = findStudent(req.params.id);
  if (!student) return res.status(404).json({ error: 'Student not found.' });
  const courseCode = req.body.courseCode;
  if (!courseCode) return res.status(400).json({ error: 'Course code is required.' });
  const course = findCourse(courseCode);
  if (!course) return res.status(404).json({ error: 'Course not found.' });
  if (student.courses.some((item) => item.code === course.code)) {
    return res.status(409).json({ error: 'Student already enrolled in course.' });
  }
  student.courses.push({ ...course, gradePoints: 0, letterGrade: letterGradeFromPoints(0) });
  student.cgpa = calculateCGPA(student);
  saveData();
  res.json(student);
});

app.put('/api/students/:id/grade', (req, res) => {
  const student = findStudent(req.params.id);
  if (!student) return res.status(404).json({ error: 'Student not found.' });
  const courseCode = req.body.courseCode;
  const gradePoints = Number(req.body.gradePoints);
  if (!courseCode || Number.isNaN(gradePoints) || gradePoints < 0 || gradePoints > 4) {
    return res.status(400).json({ error: 'Valid course code and grade points (0.0 - 4.0) are required.' });
  }
  const course = student.courses.find((item) => item.code === courseCode.toUpperCase());
  if (!course) return res.status(404).json({ error: 'Student is not enrolled in that course.' });
  course.gradePoints = gradePoints;
  course.letterGrade = letterGradeFromPoints(gradePoints);
  student.cgpa = calculateCGPA(student);
  saveData();
  res.json(student);
});

app.get('/api/stats', (req, res) => {
  const total = store.students.length;
  const undergraduates = store.students.filter((s) => s.type === 'Undergraduate').length;
  const postgraduates = store.students.filter((s) => s.type === 'Postgraduate').length;
  const avgCGPA = total === 0 ? 0 : parseFloat((store.students.reduce((sum, s) => sum + s.cgpa, 0) / total).toFixed(2));
  const highest = store.students.reduce((best, s) => (!best || s.cgpa > best.cgpa ? s : best), null);
  const lowest = store.students.reduce((worst, s) => (!worst || s.cgpa < worst.cgpa ? s : worst), null);
  res.json({
    total,
    undergraduates,
    postgraduates,
    averageCGPA: avgCGPA,
    highestCGPA: highest ? highest.cgpa : 0,
    highestStudent: highest ? highest.name : null,
    lowestCGPA: lowest ? lowest.cgpa : 0,
    courseCount: store.courses.length
  });
});

app.get('/api/ranking', (req, res) => {
  const ranking = [...store.students].sort((a, b) => b.cgpa - a.cgpa).map((student, index) => ({
    rank: index + 1,
    id: student.id,
    name: student.name,
    type: student.type,
    cgpa: student.cgpa
  }));
  res.json(ranking);
});

app.get('*', (req, res) => {
  res.sendFile(path.join(__dirname, 'public', 'index.html'));
});

loadData();
initDemoData();
saveData();

app.listen(PORT, () => {
  console.log(`Student Management website running at http://localhost:${PORT}`);
});
