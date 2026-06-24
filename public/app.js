const api = {
  students: '/api/students',
  courses: '/api/courses',
  stats: '/api/stats',
  ranking: '/api/ranking'
};

const get = async (url) => {
  const response = await fetch(url);
  if (!response.ok) throw new Error(await response.text());
  return response.json();
};

const post = async (url, body) => {
  const response = await fetch(url, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(body)
  });
  if (!response.ok) throw new Error(await response.text());
  return response.json();
};

const put = async (url, body) => {
  const response = await fetch(url, {
    method: 'PUT',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(body)
  });
  if (!response.ok) throw new Error(await response.text());
  return response.json();
};

const createItem = (title, details) => {
  const el = document.createElement('div');
  el.className = 'item';
  el.innerHTML = `<strong>${title}</strong>${details}`;
  return el;
};

const showError = (message) => {
  alert(message);
};

const renderStudents = (students) => {
  const container = document.getElementById('student-list');
  container.innerHTML = '';
  students.forEach((student) => {
    const lines = [
      `ID: ${student.id}`,
      `Email: ${student.email}`,
      `Department: ${student.department}`,
      `Year: ${student.year}`,
      `CGPA: ${student.cgpa.toFixed(2)}`,
      `Type: ${student.type}`
    ];
    if (student.type === 'Undergraduate') {
      lines.push(`Major: ${student.major}`);
      lines.push(`Scholarship: ${student.scholarship ? 'Yes' : 'No'}`);
    } else {
      lines.push(`Research: ${student.researchTopic}`);
      lines.push(`Supervisor: ${student.supervisor}`);
      lines.push(`Funded: ${student.funded ? 'Yes' : 'No'}`);
    }
    lines.push(`Courses: ${student.courses.length}`);
    const details = `<p>${lines.join(' | ')}</p>`;
    container.appendChild(createItem(student.name, details));
  });
};

const renderCourses = (courses) => {
  const container = document.getElementById('course-list');
  container.innerHTML = '';
  courses.forEach((course) => {
    const details = `<p>Credits: ${course.credits} | Grade: ${course.letterGrade}</p>`;
    container.appendChild(createItem(`${course.code} - ${course.name}`, details));
  });
};

const renderStats = (stats) => {
  const container = document.getElementById('stats-panel');
  container.innerHTML = `
    <div class="stat-card"><h3>Total Students</h3><p>${stats.total}</p></div>
    <div class="stat-card"><h3>Undergraduates</h3><p>${stats.undergraduates}</p></div>
    <div class="stat-card"><h3>Postgraduates</h3><p>${stats.postgraduates}</p></div>
    <div class="stat-card"><h3>Average CGPA</h3><p>${stats.averageCGPA}</p></div>
    <div class="stat-card"><h3>Top Student</h3><p>${stats.highestStudent || 'N/A'} (${stats.highestCGPA})</p></div>
    <div class="stat-card"><h3>Course Count</h3><p>${stats.courseCount}</p></div>
  `;
};

const renderRanking = (ranking) => {
  const container = document.getElementById('ranking-panel');
  container.innerHTML = '<h3>Rankings</h3>';
  ranking.forEach((student) => {
    const item = document.createElement('div');
    item.className = 'rank-card';
    item.innerHTML = `<strong>Rank ${student.rank}</strong><p>${student.name} | ${student.type} | CGPA: ${student.cgpa.toFixed(2)}</p>`;
    container.appendChild(item);
  });
};

const loadDashboard = async () => {
  try {
    const [students, courses, stats, ranking] = await Promise.all([
      get(api.students),
      get(api.courses),
      get(api.stats),
      get(api.ranking)
    ]);
    renderStudents(students);
    renderCourses(courses);
    renderStats(stats);
    renderRanking(ranking);
  } catch (error) {
    showError(error.message);
  }
};

const toggleStudentFields = () => {
  const type = document.getElementById('student-type').value;
  const undergrad = document.getElementById('undergrad-fields');
  const undergradScholar = document.getElementById('undergrad-scholarship');
  const postgradFields = document.getElementById('postgrad-fields');
  const postgradSupervisor = document.getElementById('postgrad-supervisor');
  const postgradFunded = document.getElementById('postgrad-funded');
  if (type === 'Undergraduate') {
    undergrad.classList.remove('hidden');
    undergradScholar.classList.remove('hidden');
    postgradFields.classList.add('hidden');
    postgradSupervisor.classList.add('hidden');
    postgradFunded.classList.add('hidden');
  } else {
    undergrad.classList.add('hidden');
    undergradScholar.classList.add('hidden');
    postgradFields.classList.remove('hidden');
    postgradSupervisor.classList.remove('hidden');
    postgradFunded.classList.remove('hidden');
  }
};

const bindEvents = () => {
  document.getElementById('refresh-students').addEventListener('click', loadDashboard);
  document.getElementById('refresh-courses').addEventListener('click', loadDashboard);
  document.getElementById('student-type').addEventListener('change', toggleStudentFields);

  document.getElementById('student-form').addEventListener('submit', async (event) => {
    event.preventDefault();
    try {
      const student = {
        id: Number(document.getElementById('student-id').value),
        name: document.getElementById('student-name').value,
        age: Number(document.getElementById('student-age').value),
        email: document.getElementById('student-email').value,
        department: document.getElementById('student-dept').value,
        year: Number(document.getElementById('student-year').value),
        type: document.getElementById('student-type').value
      };
      if (student.type === 'Undergraduate') {
        student.major = document.getElementById('student-major').value;
        student.scholarship = document.getElementById('student-scholarship').value === 'true';
      } else {
        student.researchTopic = document.getElementById('student-topic').value;
        student.supervisor = document.getElementById('student-supervisor').value;
        student.funded = document.getElementById('student-funded').value === 'true';
      }
      await post(api.students, student);
      loadDashboard();
      event.target.reset();
    } catch (error) {
      showError(error.message);
    }
  });

  document.getElementById('course-form').addEventListener('submit', async (event) => {
    event.preventDefault();
    try {
      const course = {
        code: document.getElementById('course-code').value,
        name: document.getElementById('course-name').value,
        credits: Number(document.getElementById('course-credits').value)
      };
      await post(api.courses, course);
      loadDashboard();
      event.target.reset();
    } catch (error) {
      showError(error.message);
    }
  });

  document.getElementById('enroll-form').addEventListener('submit', async (event) => {
    event.preventDefault();
    try {
      const studentId = Number(document.getElementById('enroll-id').value);
      const courseCode = document.getElementById('enroll-course').value;
      await post(`${api.students}/${studentId}/enroll`, { courseCode });
      loadDashboard();
      event.target.reset();
    } catch (error) {
      showError(error.message);
    }
  });

  document.getElementById('grade-form').addEventListener('submit', async (event) => {
    event.preventDefault();
    try {
      const studentId = Number(document.getElementById('grade-id').value);
      const courseCode = document.getElementById('grade-course').value;
      const gradePoints = Number(document.getElementById('grade-points').value);
      await put(`${api.students}/${studentId}/grade`, { courseCode, gradePoints });
      loadDashboard();
      event.target.reset();
    } catch (error) {
      showError(error.message);
    }
  });
};

window.addEventListener('DOMContentLoaded', () => {
  bindEvents();
  toggleStudentFields();
  loadDashboard();
});
